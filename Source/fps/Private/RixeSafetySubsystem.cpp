// RIXE phase 3 item 6 (minimal community safety): local block list and player reports.
#include "RixeSafetySubsystem.h"
#include "RixeOnlineSubsystem.h"
#include "RixePlayerState.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "IOnlineSubsystemEOS.h"
#include "IEOSSDKManager.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

#include "eos_sdk.h"
#include "eos_reports.h"

DEFINE_LOG_CATEGORY_STATIC(LogRixeSafety, Log, All);

namespace RixeSafety
{
	constexpr double TargetCooldown = 600.0;	// one report per target per 10 minutes
	constexpr double WindowSeconds = 3600.0;	// at most 5 reports per hour
	constexpr int32 MaxPerWindow = 5;
	constexpr int32 MaxContext = 200;

	using FWeakSub = TWeakObjectPtr<URixeSafetySubsystem>;

	static void EOS_CALL OnReportSent(const EOS_Reports_SendPlayerBehaviorReportCompleteCallbackInfo* Data)
	{
		FWeakSub* Weak = static_cast<FWeakSub*>(Data->ClientData);
		if (URixeSafetySubsystem* Sub = Weak->Get())
		{
			Sub->HandleReportResult(static_cast<int32>(Data->ResultCode));
		}
		delete Weak;
	}

	static bool ParseCategory(const FString& In, EOS_EPlayerReportsCategory& Out, FString& Canonical)
	{
		const FString C = In.ToLower();
		if (C == TEXT("harcelement") || C == TEXT("harassment")) { Out = EOS_EPlayerReportsCategory::EOS_PRC_VerbalAbuse; Canonical = TEXT("harassment"); return true; }
		if (C == TEXT("triche") || C == TEXT("cheating")) { Out = EOS_EPlayerReportsCategory::EOS_PRC_Cheating; Canonical = TEXT("cheating"); return true; }
		if (C == TEXT("spam")) { Out = EOS_EPlayerReportsCategory::EOS_PRC_Spamming; Canonical = TEXT("spam"); return true; }
		if (C == TEXT("inapproprie") || C == TEXT("inappropriate")) { Out = EOS_EPlayerReportsCategory::EOS_PRC_OffensiveProfile; Canonical = TEXT("inappropriate"); return true; }
		if (C == TEXT("sabotage")) { Out = EOS_EPlayerReportsCategory::EOS_PRC_Other; Canonical = TEXT("sabotage"); return true; }
		return false;
	}

	static FString Sanitize(const FString& In, int32 MaxLen)
	{
		FString Out;
		for (const TCHAR C : In)
		{
			Out.AppendChar(FChar::IsPrint(C) ? C : TEXT(' '));
		}
		Out.TrimStartAndEndInline();
		return Out.Left(MaxLen);
	}
}

void URixeSafetySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Load();
	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetTimerManager().SetTimer(TickHandle, FTimerDelegate::CreateUObject(this, &URixeSafetySubsystem::Tick), 2.0f, true, 1.0f);
	}
}

void URixeSafetySubsystem::Deinitialize()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetTimerManager().ClearTimer(TickHandle);
	}
	Super::Deinitialize();
}

FString URixeSafetySubsystem::FilePath() const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("RixeSafety"), TEXT("Blocked.txt"));
}

FString URixeSafetySubsystem::CleanName(const FString& Name)
{
	return RixeSafety::Sanitize(Name, 32).ToLower();
}

void URixeSafetySubsystem::Load()
{
	Blocked.Reset();
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *FilePath()))
	{
		return;
	}
	for (const FString& Line : Lines)
	{
		FString Name, Id;
		if (!Line.Split(TEXT("\t"), &Name, &Id))
		{
			Name = Line;
		}
		Name = CleanName(Name);
		if (!Name.IsEmpty())
		{
			Blocked.Add({Name, ARixePlayerState::IsValidProductUserId(Id) ? Id : FString()});
		}
	}
}

void URixeSafetySubsystem::Save() const
{
	TArray<FString> Lines;
	for (const FBlockEntry& E : Blocked)
	{
		Lines.Add(E.Name + TEXT("\t") + E.ProductUserId);
	}
	FFileHelper::SaveStringArrayToFile(Lines, *FilePath());
}

APlayerState* URixeSafetySubsystem::FindPlayer(const FString& Name) const
{
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!GS)
	{
		return nullptr;
	}
	// Several players can share a display name (for example two instances on one PC): prefer someone else.
	const FString Wanted = CleanName(Name);
	const APlayerController* LocalPC = GetGameInstance()->GetFirstLocalPlayerController();
	const APlayerState* LocalPS = LocalPC ? LocalPC->PlayerState : nullptr;
	APlayerState* Fallback = nullptr;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (PS && !PS->IsABot() && CleanName(PS->GetPlayerName()) == Wanted)
		{
			if (PS != LocalPS)
			{
				return PS;
			}
			Fallback = PS;
		}
	}
	return Fallback;
}

bool URixeSafetySubsystem::IsBlocked(const FString& Name) const
{
	const FString N = CleanName(Name);
	return Blocked.ContainsByPredicate([&N](const FBlockEntry& E) { return E.Name == N; });
}

TArray<FString> URixeSafetySubsystem::GetBlockedNames() const
{
	TArray<FString> Names;
	for (const FBlockEntry& E : Blocked)
	{
		Names.Add(E.Name);
	}
	return Names;
}

FString URixeSafetySubsystem::BlockPlayer(const FString& Name)
{
	const FString N = CleanName(Name);
	if (N.IsEmpty())
	{
		return TEXT("Blocage : indique un nom (/block nom).");
	}
	FString Id;
	if (const ARixePlayerState* PS = Cast<ARixePlayerState>(FindPlayer(N)))
	{
		Id = PS->RixeProductUserId;
	}
	if (FBlockEntry* E = Blocked.FindByPredicate([&N](const FBlockEntry& X) { return X.Name == N; }))
	{
		if (!Id.IsEmpty()) { E->ProductUserId = Id; }
	}
	else
	{
		Blocked.Add({N, Id});
	}
	Save();
	SyncMutedNames();
	ApplyVoiceMutes();
	return FString::Printf(TEXT("Joueur bloque : %s (chat masque et voix coupee sur ce PC)."), *N);
}

FString URixeSafetySubsystem::UnblockPlayer(const FString& Name)
{
	const FString N = CleanName(Name);
	const int32 Removed = Blocked.RemoveAll([&N](const FBlockEntry& E) { return E.Name == N; });
	Save();
	if (Removed == 0)
	{
		return FString::Printf(TEXT("%s n'est pas bloque."), *N);
	}
	// Remove from the Blueprint mute list too, and restore voice.
	if (UGameInstance* GI = GetGameInstance())
	{
		if (FArrayProperty* Prop = FindFProperty<FArrayProperty>(GI->GetClass(), TEXT("RixeMutedNames")))
		{
			if (CastField<FStrProperty>(Prop->Inner))
			{
				TArray<FString>* Arr = Prop->ContainerPtrToValuePtr<TArray<FString>>(GI);
				Arr->Remove(N);
			}
		}
		if (APlayerController* PC = GI->GetFirstLocalPlayerController())
		{
			if (APlayerState* PS = FindPlayer(N))
			{
				PC->GameplayUnmutePlayer(PS->GetUniqueId());
			}
		}
	}
	return FString::Printf(TEXT("Joueur debloque : %s."), *N);
}

void URixeSafetySubsystem::SyncMutedNames() const
{
	// BP_RixeGameInstance.RixeMutedNames already hides chat lines; blocked players are added to it.
	UGameInstance* GI = GetGameInstance();
	FArrayProperty* Prop = GI ? FindFProperty<FArrayProperty>(GI->GetClass(), TEXT("RixeMutedNames")) : nullptr;
	if (!Prop || !CastField<FStrProperty>(Prop->Inner))
	{
		return;
	}
	TArray<FString>* Arr = Prop->ContainerPtrToValuePtr<TArray<FString>>(GI);
	for (const FBlockEntry& E : Blocked)
	{
		Arr->AddUnique(E.Name);
	}
}

void URixeSafetySubsystem::ApplyVoiceMutes() const
{
	UGameInstance* GI = GetGameInstance();
	APlayerController* PC = GI ? GI->GetFirstLocalPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}
	for (const FBlockEntry& E : Blocked)
	{
		APlayerState* PS = FindPlayer(E.Name);
		if (PS && PS->GetUniqueId().IsValid())
		{
			PC->GameplayMutePlayer(PS->GetUniqueId());
		}
	}
}

void URixeSafetySubsystem::Tick()
{
	SyncMutedNames();
	ApplyVoiceMutes();

	// Publish the local EOS identity on our own player state so others can report or block it reliably.
	UGameInstance* GI = GetGameInstance();
	URixeOnlineSubsystem* EOS = GI ? GI->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	APlayerController* PC = GI ? GI->GetFirstLocalPlayerController() : nullptr;
	if (EOS && EOS->IsLoggedIn() && PC)
	{
		if (ARixePlayerState* PS = PC->GetPlayerState<ARixePlayerState>())
		{
			PS->PushProductUserId(EOS->GetProductUserId());
		}
	}
}

FString URixeSafetySubsystem::ReportPlayer(const FString& Name, const FString& Category, const FString& Context)
{
	EOS_EPlayerReportsCategory EosCategory;
	FString Canonical;
	if (!RixeSafety::ParseCategory(Category, EosCategory, Canonical))
	{
		return TEXT("Signalement : categorie inconnue. Choix : harcelement, triche, spam, inapproprie, sabotage.");
	}
	UGameInstance* GI = GetGameInstance();
	APlayerController* PC = GI ? GI->GetFirstLocalPlayerController() : nullptr;
	const ARixePlayerState* Target = Cast<ARixePlayerState>(FindPlayer(Name));
	if (!Target)
	{
		return FString::Printf(TEXT("Signalement : aucun joueur nomme %s dans cette partie."), *CleanName(Name));
	}
	URixeOnlineSubsystem* EOS = GI ? GI->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	const bool bSameIdentity = EOS && !Target->RixeProductUserId.IsEmpty() && Target->RixeProductUserId == EOS->GetProductUserId();
	if ((PC && Target == PC->PlayerState) || bSameIdentity)
	{
		return TEXT("Signalement : impossible de se signaler soi-meme.");
	}

	const double Now = FPlatformTime::Seconds();
	ReportTimes.RemoveAll([Now](double T) { return Now - T > RixeSafety::WindowSeconds; });
	const FString Key = Target->RixeProductUserId.IsEmpty() ? CleanName(Name) : Target->RixeProductUserId;
	if (const double* Last = LastReportByTarget.Find(Key); Last && Now - *Last < RixeSafety::TargetCooldown)
	{
		return TEXT("Signalement deja envoye pour ce joueur recemment.");
	}
	if (ReportTimes.Num() >= RixeSafety::MaxPerWindow)
	{
		return TEXT("Trop de signalements en peu de temps : reessaie plus tard.");
	}

	if (!EOS || !EOS->IsLoggedIn() || !ARixePlayerState::IsValidProductUserId(Target->RixeProductUserId))
	{
		return TEXT("Signalement non envoye : il faut que les deux joueurs soient connectes a EOS (mode LAN sans service de signalement).");
	}

	EOS_HReports Reports = nullptr;
	if (IOnlineSubsystem* OSS = Online::GetSubsystem(GI->GetWorld(), FName(TEXT("EOS"))))
	{
		IEOSPlatformHandlePtr Platform = static_cast<IOnlineSubsystemEOS*>(OSS)->GetEOSPlatformHandle();
		if (Platform.IsValid())
		{
			const EOS_HPlatform PlatformHandle = *Platform;
			Reports = PlatformHandle ? EOS_Platform_GetReportsInterface(PlatformHandle) : nullptr;
		}
	}
	if (!Reports)
	{
		return TEXT("Signalement non envoye : service EOS indisponible.");
	}

	const FString Message = FString::Printf(TEXT("[%s] %s"), *Canonical, *RixeSafety::Sanitize(Context, RixeSafety::MaxContext));
	const FTCHARToUTF8 Reporter(*EOS->GetProductUserId());
	const FTCHARToUTF8 Reported(*Target->RixeProductUserId);
	const FTCHARToUTF8 MessageUtf8(*Message);

	EOS_Reports_SendPlayerBehaviorReportOptions Options = {};
	Options.ApiVersion = EOS_REPORTS_SENDPLAYERBEHAVIORREPORT_API_LATEST;
	Options.ReporterUserId = EOS_ProductUserId_FromString(Reporter.Get());
	Options.ReportedUserId = EOS_ProductUserId_FromString(Reported.Get());
	Options.Category = EosCategory;
	Options.Message = MessageUtf8.Get();
	Options.Context = nullptr;
	EOS_Reports_SendPlayerBehaviorReport(Reports, &Options, new RixeSafety::FWeakSub(this), &RixeSafety::OnReportSent);

	LastReportByTarget.Add(Key, Now);
	ReportTimes.Add(Now);
	UE_LOG(LogRixeSafety, Log, TEXT("Report sent to EOS: category=%s, context length=%d."), *Canonical, Message.Len());
	return FString::Printf(TEXT("Signalement envoye (%s). Merci, il sera examine ; aucune sanction automatique."), *Canonical);
}

void URixeSafetySubsystem::HandleReportResult(int32 ResultCode)
{
	const EOS_EResult Result = static_cast<EOS_EResult>(ResultCode);
	UE_LOG(LogRixeSafety, Log, TEXT("EOS report result: %s"), UTF8_TO_TCHAR(EOS_EResult_ToString(Result)));
}

bool URixeSafetySubsystem::HandleChatCommand(const FString& Msg, FString& OutNote)
{
	FString Line = Msg.TrimStartAndEnd();
	if (!Line.StartsWith(TEXT("/")))
	{
		return false;
	}
	TArray<FString> Parts;
	Line.ParseIntoArrayWS(Parts);
	const FString Cmd = Parts.Num() > 0 ? Parts[0].ToLower() : FString();
	if (Cmd == TEXT("/block"))
	{
		OutNote = Parts.Num() > 1 ? BlockPlayer(Parts[1]) : TEXT("Usage : /block nom");
		return true;
	}
	if (Cmd == TEXT("/unblock"))
	{
		OutNote = Parts.Num() > 1 ? UnblockPlayer(Parts[1]) : TEXT("Usage : /unblock nom");
		return true;
	}
	if (Cmd == TEXT("/blocks"))
	{
		const TArray<FString> Names = GetBlockedNames();
		OutNote = Names.Num() ? TEXT("Bloques : ") + FString::Join(Names, TEXT(", ")) : TEXT("Aucun joueur bloque.");
		return true;
	}
	if (Cmd == TEXT("/report"))
	{
		if (Parts.Num() < 3)
		{
			OutNote = TEXT("Usage : /report nom categorie [contexte]. Categories : harcelement, triche, spam, inapproprie, sabotage.");
			return true;
		}
		FString Context;
		for (int32 i = 3; i < Parts.Num(); ++i)
		{
			Context += (i > 3 ? TEXT(" ") : TEXT("")) + Parts[i];
		}
		OutNote = ReportPlayer(Parts[1], Parts[2], Context);
		return true;
	}
	return false;
}
