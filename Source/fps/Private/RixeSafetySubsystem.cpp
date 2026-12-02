// RIXE phase 3 item 6 (minimal community safety): local block list and player reports.
#include "RixeSafetySubsystem.h"
#include "RixeOnlineSubsystem.h"
#include "RixePlayerState.h"
#include "RixePrivateCodeSubsystem.h"
#include "RixeCrosshair.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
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
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;	// EOS calls again with the final result and the same ClientData
		}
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

APlayerState* URixeSafetySubsystem::FindPlayer(const FString& Name, bool* bOutAmbiguous) const
{
	if (bOutAmbiguous)
	{
		*bOutAmbiguous = false;
	}
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!GS)
	{
		return nullptr;
	}
	// Display names are chosen by players and need not be unique: never pick the local player, and report
	// ambiguity when several other players match so the caller can refuse instead of targeting the wrong one.
	const FString Wanted = CleanName(Name);
	const APlayerState* LocalPS = LocalPlayerState();
	APlayerState* Found = nullptr;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (PS && PS != LocalPS && !PS->IsABot() && CleanName(PS->GetPlayerName()) == Wanted)
		{
			if (Found)
			{
				if (bOutAmbiguous)
				{
					*bOutAmbiguous = true;
				}
				return nullptr;
			}
			Found = PS;
		}
	}
	return Found;
}

APlayerState* URixeSafetySubsystem::LocalPlayerState() const
{
	const APlayerController* PC = GetGameInstance() ? GetGameInstance()->GetFirstLocalPlayerController() : nullptr;
	return PC ? PC->PlayerState : nullptr;
}

bool URixeSafetySubsystem::IsLocalIdentity(const FString& Id) const
{
	const URixeOnlineSubsystem* EOS = GetGameInstance() ? GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	return EOS && !Id.IsEmpty() && Id.Equals(EOS->GetProductUserId(), ESearchCase::IgnoreCase);
}

bool URixeSafetySubsystem::EntryMatches(const FBlockEntry& E, const APlayerState* PS)
{
	if (!PS || PS->IsABot())
	{
		return false;
	}
	// The verified EOS id wins over the display name when both sides have one.
	const ARixePlayerState* R = Cast<ARixePlayerState>(PS);
	if (!E.ProductUserId.IsEmpty() && R && !R->RixeProductUserId.IsEmpty())
	{
		return E.ProductUserId.Equals(R->RixeProductUserId, ESearchCase::IgnoreCase);
	}
	return E.Name == CleanName(PS->GetPlayerName());
}

bool URixeSafetySubsystem::IsPlayerStateBlocked(const APlayerState* PS) const
{
	return PS && PS != LocalPlayerState() && Blocked.ContainsByPredicate([PS](const FBlockEntry& E) { return EntryMatches(E, PS); });
}

bool URixeSafetySubsystem::IsProductUserIdBlocked(const FString& ProductUserId) const
{
	return !ProductUserId.IsEmpty() && Blocked.ContainsByPredicate([&ProductUserId](const FBlockEntry& E)
	{
		return !E.ProductUserId.IsEmpty() && E.ProductUserId.Equals(ProductUserId, ESearchCase::IgnoreCase);
	});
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
	const APlayerState* LocalPS = LocalPlayerState();
	if (LocalPS && CleanName(LocalPS->GetPlayerName()) == N && !FindPlayer(N))
	{
		return TEXT("Blocage : impossible de se bloquer soi-meme.");
	}
	bool bAmbiguous = false;
	FString Id;
	if (const ARixePlayerState* PS = Cast<ARixePlayerState>(FindPlayer(N, &bAmbiguous)))
	{
		Id = PS->RixeProductUserId;
	}
	if (IsLocalIdentity(Id))
	{
		return TEXT("Blocage : impossible de se bloquer soi-meme.");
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
	return bAmbiguous
		? FString::Printf(TEXT("Joueur bloque : %s (plusieurs joueurs portent ce nom : tous sont masques sur ce PC)."), *N)
		: FString::Printf(TEXT("Joueur bloque : %s (chat masque et voix coupee sur ce PC)."), *N);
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
	// Remove from the Blueprint mute list too; ApplyVoiceMutes restores voice for players no longer blocked.
	if (UGameInstance* GI = GetGameInstance())
	{
		if (FArrayProperty* Prop = FindFProperty<FArrayProperty>(GI->GetClass(), TEXT("RixeMutedNames")))
		{
			if (CastField<FStrProperty>(Prop->Inner))
			{
				TArray<FString>* Arr = Prop->ContainerPtrToValuePtr<TArray<FString>>(GI);
				Arr->Remove(N);
				for (const FString& Extra : NamesAddedById)
				{
					Arr->Remove(Extra);
				}
			}
		}
	}
	NamesAddedById.Reset();
	SyncMutedNames();
	ApplyVoiceMutes();
	return FString::Printf(TEXT("Joueur debloque : %s."), *N);
}

void URixeSafetySubsystem::SyncMutedNames()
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
	// A blocked player who changed display name is still matched by EOS id: hide the new name too.
	const UWorld* World = GI->GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (GS)
	{
		for (const APlayerState* PS : GS->PlayerArray)
		{
			if (IsPlayerStateBlocked(PS))
			{
				const FString Current = CleanName(PS->GetPlayerName());
				if (!Current.IsEmpty() && !Arr->Contains(Current))
				{
					Arr->Add(Current);
					NamesAddedById.AddUnique(Current);
				}
			}
		}
	}
}

void URixeSafetySubsystem::ApplyVoiceMutes()
{
	UGameInstance* GI = GetGameInstance();
	APlayerController* PC = GI ? GI->GetFirstLocalPlayerController() : nullptr;
	const UWorld* World = GI ? GI->GetWorld() : nullptr;
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!PC || !GS)
	{
		return;
	}
	// Purely local mute: ClientMutePlayer/ClientUnmutePlayer run on this machine and are symmetric
	// (GameplayMutePlayer leaves a "Muted" reason that GameplayUnmutePlayer never clears).
	TSet<FString> Wanted;
	for (const APlayerState* PS : GS->PlayerArray)
	{
		if (IsPlayerStateBlocked(PS) && PS->GetUniqueId().IsValid())
		{
			const FString Key = PS->GetUniqueId().ToString();
			Wanted.Add(Key);
			if (!VoiceMuted.Contains(Key))
			{
				PC->ClientMutePlayer(PS->GetUniqueId());
				VoiceMuted.Add(Key, PS->GetUniqueId());
			}
		}
	}
	for (auto It = VoiceMuted.CreateIterator(); It; ++It)
	{
		if (!Wanted.Contains(It.Key()))
		{
			PC->ClientUnmutePlayer(It.Value());
			It.RemoveCurrent();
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
		ARixePlayerState* PS = PC->GetPlayerState<ARixePlayerState>();
		if (PS && PS->RixeProductUserId != EOS->GetProductUserId())
		{
			PS->PushProductUserId(EOS->GetProductUserId(), EOS->CopyIdToken());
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
	bool bAmbiguous = false;
	const ARixePlayerState* Target = Cast<ARixePlayerState>(FindPlayer(Name, &bAmbiguous));
	if (bAmbiguous)
	{
		return TEXT("Signalement : plusieurs joueurs portent ce nom ; signalement non envoye pour eviter une erreur de cible.");
	}
	if (!Target)
	{
		const APlayerState* LocalPS = LocalPlayerState();
		if (LocalPS && CleanName(LocalPS->GetPlayerName()) == CleanName(Name))
		{
			return TEXT("Signalement : impossible de se signaler soi-meme.");
		}
		return FString::Printf(TEXT("Signalement : aucun joueur nomme %s dans cette partie."), *CleanName(Name));
	}
	URixeOnlineSubsystem* EOS = GI ? GI->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	if ((PC && Target == PC->PlayerState) || IsLocalIdentity(Target->RixeProductUserId))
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
	// Private match codes (/code, /join) live in their own subsystem; the HUD only calls this one.
	if (UGameInstance* GI = GetGameInstance())
	{
		if (URixePrivateCodeSubsystem* Codes = GI->GetSubsystem<URixePrivateCodeSubsystem>())
		{
			if (Codes->HandleChatCommand(Line, OutNote))
			{
				return true;
			}
		}
	}
	// Crosshair settings (/xhair) belong to the local player's crosshair subsystem.
	if (UGameInstance* GI = GetGameInstance())
	{
		if (ULocalPlayer* LP = GI->GetFirstGamePlayer())
		{
			if (URixeCrosshairSubsystem* Crosshair = LP->GetSubsystem<URixeCrosshairSubsystem>())
			{
				if (Crosshair->HandleChatCommand(Line, OutNote))
				{
					return true;
				}
			}
		}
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
