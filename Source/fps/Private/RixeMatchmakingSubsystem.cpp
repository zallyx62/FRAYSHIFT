// RIXE phase 4 item 1 (internal prototype): public lobby with automatic launch.
#include "RixeMatchmakingSubsystem.h"

#include "RixeOnlineSubsystem.h"
#include "RixePrivateCodeSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GeneralProjectSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "IOnlineSubsystemEOS.h"
#include "IEOSSDKManager.h"

#include "eos_lobby.h"
#include "eos_sdk.h"

DEFINE_LOG_CATEGORY_STATIC(LogRixeMM, Log, All);

static TAutoConsoleVariable<int32> CVarRixeMMCountdown(TEXT("rixe.mm.Countdown"), 30,
	TEXT("Public lobby: seconds between reaching the minimum of players and the automatic launch."));
static TAutoConsoleVariable<int32> CVarRixeMMMinPlayers(TEXT("rixe.mm.MinPlayers"), 2,
	TEXT("Public lobby: minimum of human players before the countdown starts (bots fill the rest)."));

namespace RixeMM
{
	using FWeak = TWeakObjectPtr<URixeMatchmakingSubsystem>;
	static const char* KeyState = "RIXESTATE";	// "waiting" (listed) or "launched"
	static const char* KeyMatch = "RIXEMATCH";	// private code of the launched match (members only)
	static constexpr uint32_t MaxMembers = 12;	// 6v6 (DECISIONS_ONLINE_MODES_2026-12-03)
	static const TCHAR* PilotMap = TEXT("/Game/Variant_Shooter/Lvl_ArenaShooter");

	struct FSearchCtx
	{
		FWeak Sub;
		EOS_HLobbySearch Search = nullptr;
		bool bMergeCheck = false;
	};

	static FString UserIdString(EOS_ProductUserId Id)
	{
		char Buffer[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
		int32_t Len = sizeof(Buffer);
		return Id && EOS_ProductUserId_ToString(Id, Buffer, &Len) == EOS_EResult::EOS_Success ? FString(UTF8_TO_TCHAR(Buffer)) : FString();
	}

	static FString ResultText(int32 Code)
	{
		return UTF8_TO_TCHAR(EOS_EResult_ToString(static_cast<EOS_EResult>(Code)));
	}

	static void EOS_CALL OnFound(const EOS_LobbySearch_FindCallbackInfo* D)
	{
		if (!EOS_EResult_IsOperationComplete(D->ResultCode)) { return; }
		FSearchCtx* Ctx = static_cast<FSearchCtx*>(D->ClientData);
		if (URixeMatchmakingSubsystem* S = Ctx->Sub.Get())
		{
			S->HandleSearchDone((int32)D->ResultCode, Ctx->Search, Ctx->bMergeCheck);
		}
		EOS_LobbySearch_Release(Ctx->Search);
		delete Ctx;
	}

	static void EOS_CALL OnCreated(const EOS_Lobby_CreateLobbyCallbackInfo* D)
	{
		if (!EOS_EResult_IsOperationComplete(D->ResultCode)) { return; }
		FWeak* W = static_cast<FWeak*>(D->ClientData);
		if (URixeMatchmakingSubsystem* S = W->Get()) { S->HandleCreated((int32)D->ResultCode, D->LobbyId ? FString(UTF8_TO_TCHAR(D->LobbyId)) : FString()); }
		delete W;
	}

	static void EOS_CALL OnJoined(const EOS_Lobby_JoinLobbyCallbackInfo* D)
	{
		if (!EOS_EResult_IsOperationComplete(D->ResultCode)) { return; }
		FWeak* W = static_cast<FWeak*>(D->ClientData);
		if (URixeMatchmakingSubsystem* S = W->Get()) { S->HandleJoined((int32)D->ResultCode, D->LobbyId ? FString(UTF8_TO_TCHAR(D->LobbyId)) : FString()); }
		delete W;
	}

	static void EOS_CALL OnUpdated(const EOS_Lobby_UpdateLobbyCallbackInfo* D)
	{
		if (!EOS_EResult_IsOperationComplete(D->ResultCode)) { return; }
		FWeak* W = static_cast<FWeak*>(D->ClientData);
		if (URixeMatchmakingSubsystem* S = W->Get()) { S->HandleUpdated((int32)D->ResultCode); }
		delete W;
	}

	static void EOS_CALL OnLeftOrDestroyed(const EOS_Lobby_LeaveLobbyCallbackInfo* D)
	{
		if (EOS_EResult_IsOperationComplete(D->ResultCode))
		{
			UE_LOG(LogRixeMM, Log, TEXT("Public lobby left: %s."), UTF8_TO_TCHAR(EOS_EResult_ToString(D->ResultCode)));
		}
	}

	static void EOS_CALL OnDestroyed(const EOS_Lobby_DestroyLobbyCallbackInfo* D)
	{
		if (EOS_EResult_IsOperationComplete(D->ResultCode))
		{
			UE_LOG(LogRixeMM, Log, TEXT("Public lobby closed: %s."), UTF8_TO_TCHAR(EOS_EResult_ToString(D->ResultCode)));
		}
	}

	static bool AddString(EOS_HLobbyModification Mod, const char* Key, const FString& Value)
	{
		const FTCHARToUTF8 Utf8(*Value);
		EOS_Lobby_AttributeData Data = {};
		Data.ApiVersion = EOS_LOBBY_ATTRIBUTEDATA_API_LATEST;
		Data.Key = Key;
		Data.Value.AsUtf8 = Utf8.Get();
		Data.ValueType = EOS_EAttributeType::EOS_AT_STRING;
		EOS_LobbyModification_AddAttributeOptions Opt = {};
		Opt.ApiVersion = EOS_LOBBYMODIFICATION_ADDATTRIBUTE_API_LATEST;
		Opt.Attribute = &Data;
		Opt.Visibility = EOS_ELobbyAttributeVisibility::EOS_LAT_PUBLIC;
		return EOS_LobbyModification_AddAttribute(Mod, &Opt) == EOS_EResult::EOS_Success;
	}

	static FString ReadString(EOS_HLobbyDetails Details, const char* Key)
	{
		EOS_LobbyDetails_CopyAttributeByKeyOptions Opt = {};
		Opt.ApiVersion = EOS_LOBBYDETAILS_COPYATTRIBUTEBYKEY_API_LATEST;
		Opt.AttrKey = Key;
		EOS_Lobby_Attribute* Attr = nullptr;
		FString Out;
		if (EOS_LobbyDetails_CopyAttributeByKey(Details, &Opt, &Attr) == EOS_EResult::EOS_Success && Attr)
		{
			if (Attr->Data && Attr->Data->ValueType == EOS_EAttributeType::EOS_AT_STRING && Attr->Data->Value.AsUtf8)
			{
				Out = UTF8_TO_TCHAR(Attr->Data->Value.AsUtf8);
			}
			EOS_Lobby_Attribute_Release(Attr);
		}
		return Out;
	}
}

void URixeMatchmakingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &URixeMatchmakingSubsystem::Tick), 1.0f);
}

void URixeMatchmakingSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	Leave();
	Super::Deinitialize();
}

FString URixeMatchmakingSubsystem::Bucket()
{
	// Playlist and build version: players of different versions never meet.
	const UGeneralProjectSettings* S = GetDefault<UGeneralProjectSettings>();
	const FString Version = S && !S->ProjectVersion.IsEmpty() ? S->ProjectVersion : TEXT("dev");
	return FString(TEXT("rixe-public:1:tdm6v6:")) + Version;
}

void* URixeMatchmakingSubsystem::LobbyHandle() const
{
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	IOnlineSubsystem* OSS = World ? Online::GetSubsystem(World, FName(TEXT("EOS"))) : IOnlineSubsystem::Get(FName(TEXT("EOS")));
	if (!OSS)
	{
		return nullptr;
	}
	IEOSPlatformHandlePtr Handle = static_cast<IOnlineSubsystemEOS*>(OSS)->GetEOSPlatformHandle();
	return Handle.IsValid() ? static_cast<void*>(EOS_Platform_GetLobbyInterface(static_cast<EOS_HPlatform>(*Handle))) : nullptr;
}

void* URixeMatchmakingSubsystem::LocalUser() const
{
	const URixeOnlineSubsystem* Online = GetGameInstance() ? GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	if (!Online || !Online->IsLoggedIn())
	{
		return nullptr;
	}
	const FTCHARToUTF8 Id(*Online->GetProductUserId());
	return EOS_ProductUserId_FromString(Id.Get());
}

void URixeMatchmakingSubsystem::Note(const FString& Text) const
{
	URixePrivateCodeSubsystem::ShowLocalNote(GetGameInstance(), Text);
}

void URixeMatchmakingSubsystem::StartSearch(FString& OutNote)
{
	const URixeOnlineSubsystem* Online = GetGameInstance() ? GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	if (!Online || !Online->IsLoggedIn() || !LobbyHandle())
	{
		OutNote = TEXT("Jouer : connexion EOS necessaire.");
		return;
	}
	if (!Online->IsP2PActive())
	{
		// Prototype rule: never give a stranger the host's IP address.
		OutNote = TEXT("Le matchmaking public (prototype) demande le transport EOS P2P (rixe.net.EOSP2P=1).");
		return;
	}
	if (Stage != EStage::Idle)
	{
		OutNote = TEXT("Recherche deja en cours (/jouer quitter pour arreter).");
		return;
	}
	Find(false);
	OutNote = TEXT("Recherche d'une partie publique...");
}

void URixeMatchmakingSubsystem::Find(bool bMergeCheck)
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (!Lobby || !User)
	{
		return;
	}
	EOS_Lobby_CreateLobbySearchOptions COpt = {};
	COpt.ApiVersion = EOS_LOBBY_CREATELOBBYSEARCH_API_LATEST;
	COpt.MaxResults = 10;
	EOS_HLobbySearch Search = nullptr;
	if (EOS_Lobby_CreateLobbySearch(Lobby, &COpt, &Search) != EOS_EResult::EOS_Success || !Search)
	{
		return;
	}
	const FTCHARToUTF8 BucketUtf8(*Bucket());
	EOS_Lobby_AttributeData BucketData = {};
	BucketData.ApiVersion = EOS_LOBBY_ATTRIBUTEDATA_API_LATEST;
	BucketData.Key = EOS_LOBBY_SEARCH_BUCKET_ID;
	BucketData.Value.AsUtf8 = BucketUtf8.Get();
	BucketData.ValueType = EOS_EAttributeType::EOS_AT_STRING;
	EOS_LobbySearch_SetParameterOptions P = {};
	P.ApiVersion = EOS_LOBBYSEARCH_SETPARAMETER_API_LATEST;
	P.Parameter = &BucketData;
	P.ComparisonOp = EOS_EComparisonOp::EOS_CO_EQUAL;
	EOS_LobbySearch_SetParameter(Search, &P);
	EOS_Lobby_AttributeData StateData = {};
	StateData.ApiVersion = EOS_LOBBY_ATTRIBUTEDATA_API_LATEST;
	StateData.Key = RixeMM::KeyState;
	StateData.Value.AsUtf8 = "waiting";
	StateData.ValueType = EOS_EAttributeType::EOS_AT_STRING;
	P.Parameter = &StateData;
	EOS_LobbySearch_SetParameter(Search, &P);

	if (!bMergeCheck)
	{
		Stage = EStage::Searching;
	}
	EOS_LobbySearch_FindOptions F = {};
	F.ApiVersion = EOS_LOBBYSEARCH_FIND_API_LATEST;
	F.LocalUserId = User;
	EOS_LobbySearch_Find(Search, &F, new RixeMM::FSearchCtx{ RixeMM::FWeak(this), Search, bMergeCheck }, &RixeMM::OnFound);
}

void URixeMatchmakingSubsystem::HandleSearchDone(int32 Result, void* SearchHandle, bool bMergeCheck)
{
	if (bMergeCheck ? Stage != EStage::Waiting : Stage != EStage::Searching)
	{
		return;	// left or moved on meanwhile
	}
	EOS_HLobbySearch Search = static_cast<EOS_HLobbySearch>(SearchHandle);
	EOS_HLobbyDetails Best = nullptr;
	FString BestId;
	const EOS_EResult R = static_cast<EOS_EResult>(Result);
	if (R == EOS_EResult::EOS_Success)
	{
		EOS_LobbySearch_GetSearchResultCountOptions COpt = {};
		COpt.ApiVersion = EOS_LOBBYSEARCH_GETSEARCHRESULTCOUNT_API_LATEST;
		const uint32_t Count = EOS_LobbySearch_GetSearchResultCount(Search, &COpt);
		for (uint32_t i = 0; i < Count; ++i)
		{
			EOS_LobbySearch_CopySearchResultByIndexOptions IOpt = {};
			IOpt.ApiVersion = EOS_LOBBYSEARCH_COPYSEARCHRESULTBYINDEX_API_LATEST;
			IOpt.LobbyIndex = i;
			EOS_HLobbyDetails Details = nullptr;
			if (EOS_LobbySearch_CopySearchResultByIndex(Search, &IOpt, &Details) != EOS_EResult::EOS_Success || !Details)
			{
				continue;
			}
			EOS_LobbyDetails_CopyInfoOptions InfoOpt = {};
			InfoOpt.ApiVersion = EOS_LOBBYDETAILS_COPYINFO_API_LATEST;
			EOS_LobbyDetails_Info* Info = nullptr;
			bool bKeep = false;
			FString Id;
			if (EOS_LobbyDetails_CopyInfo(Details, &InfoOpt, &Info) == EOS_EResult::EOS_Success && Info)
			{
				Id = Info->LobbyId ? FString(UTF8_TO_TCHAR(Info->LobbyId)) : FString();
				const FString Owner = RixeMM::UserIdString(Info->LobbyOwnerUserId);
				bKeep = Info->AvailableSlots > 0 && !Id.IsEmpty() && Id != LobbyId
					&& !URixePrivateCodeSubsystem::IsBlockedId(GetGameInstance(), Owner)
					// merge rule: a lone lobby only moves to a lobby with a smaller id, so two lone lobbies never swap
					&& (!bMergeCheck || Id < LobbyId);
				EOS_LobbyDetails_Info_Release(Info);
			}
			if (bKeep && (!Best || Id < BestId))
			{
				if (Best)
				{
					EOS_LobbyDetails_Release(Best);
				}
				Best = Details;
				BestId = Id;
			}
			else
			{
				EOS_LobbyDetails_Release(Details);
			}
		}
	}
	if (!Best)
	{
		if (!bMergeCheck)
		{
			UE_LOG(LogRixeMM, Log, TEXT("Public lobby: none found (%s), creating one."), *RixeMM::ResultText(Result));
			Create();
		}
		return;
	}
	if (bMergeCheck)
	{
		UE_LOG(LogRixeMM, Log, TEXT("Public lobby: another lone lobby exists, moving to it."));
		DestroyOrLeave(true);
	}
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_Lobby_JoinLobbyOptions J = {};
	J.ApiVersion = EOS_LOBBY_JOINLOBBY_API_LATEST;
	J.LobbyDetailsHandle = Best;
	J.LocalUserId = static_cast<EOS_ProductUserId>(LocalUser());
	J.bPresenceEnabled = EOS_FALSE;
	Stage = EStage::Joining;
	EOS_Lobby_JoinLobby(Lobby, &J, new RixeMM::FWeak(this), &RixeMM::OnJoined);
	EOS_LobbyDetails_Release(Best);
}

void URixeMatchmakingSubsystem::Create()
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (!Lobby || !User)
	{
		Stage = EStage::Idle;
		return;
	}
	const FTCHARToUTF8 BucketUtf8(*Bucket());
	EOS_Lobby_CreateLobbyOptions Opt = {};
	Opt.ApiVersion = EOS_LOBBY_CREATELOBBY_API_LATEST;
	Opt.LocalUserId = User;
	Opt.MaxLobbyMembers = RixeMM::MaxMembers;
	Opt.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED;
	Opt.bPresenceEnabled = EOS_FALSE;
	Opt.bAllowInvites = EOS_FALSE;
	Opt.BucketId = BucketUtf8.Get();
	Opt.bDisableHostMigration = EOS_FALSE;	// if the owner leaves before the launch, another member takes over
	Opt.bEnableRTCRoom = EOS_FALSE;
	Opt.bEnableJoinById = EOS_FALSE;
	Stage = EStage::Creating;
	EOS_Lobby_CreateLobby(Lobby, &Opt, new RixeMM::FWeak(this), &RixeMM::OnCreated);
}

void URixeMatchmakingSubsystem::HandleCreated(int32 Result, const FString& NewLobbyId)
{
	if (Stage != EStage::Creating)
	{
		return;
	}
	if (static_cast<EOS_EResult>(Result) != EOS_EResult::EOS_Success || NewLobbyId.IsEmpty())
	{
		Stage = EStage::Idle;
		Note(FString::Printf(TEXT("Jouer : creation du lobby impossible (%s)."), *RixeMM::ResultText(Result)));
		return;
	}
	LobbyId = NewLobbyId;
	Stage = EStage::Waiting;
	JoinedAt = LastWaitNote = LastMergeCheck = FPlatformTime::Seconds();
	CountdownEnd = 0.0;
	PublishedCode.Reset();
	FollowedCode.Reset();
	LastMembers = 1;
	SetAttributes(TEXT("waiting"), FString());
	UE_LOG(LogRixeMM, Log, TEXT("Public lobby created (owner, %s)."), *Bucket());
	Note(TEXT("Lobby public cree : en attente de joueurs (6 contre 6, bots en renfort)."));
}

void URixeMatchmakingSubsystem::HandleJoined(int32 Result, const FString& JoinedLobbyId)
{
	if (Stage != EStage::Joining)
	{
		return;
	}
	if (static_cast<EOS_EResult>(Result) != EOS_EResult::EOS_Success || JoinedLobbyId.IsEmpty())
	{
		UE_LOG(LogRixeMM, Log, TEXT("Public lobby: join failed (%s), searching again."), *RixeMM::ResultText(Result));
		Stage = EStage::Idle;
		LobbyId.Reset();
		FString Ignored;
		StartSearch(Ignored);
		return;
	}
	LobbyId = JoinedLobbyId;
	Stage = EStage::Waiting;
	JoinedAt = LastWaitNote = LastMergeCheck = FPlatformTime::Seconds();
	FollowedCode.Reset();
	FString Owner, State, Code;
	int32 Members = 0;
	ReadLobby(Owner, Members, State, Code);
	LastMembers = Members;
	UE_LOG(LogRixeMM, Log, TEXT("Public lobby joined (%d/%d)."), Members, (int32)RixeMM::MaxMembers);
	Note(FString::Printf(TEXT("Lobby public rejoint : %d/%d joueurs."), Members, (int32)RixeMM::MaxMembers));
}

bool URixeMatchmakingSubsystem::ReadLobby(FString& OutOwner, int32& OutMembers, FString& OutState, FString& OutCode) const
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (!Lobby || !User || LobbyId.IsEmpty())
	{
		return false;
	}
	const FTCHARToUTF8 IdUtf8(*LobbyId);
	EOS_Lobby_CopyLobbyDetailsHandleOptions COpt = {};
	COpt.ApiVersion = EOS_LOBBY_COPYLOBBYDETAILSHANDLE_API_LATEST;
	COpt.LobbyId = IdUtf8.Get();
	COpt.LocalUserId = User;
	EOS_HLobbyDetails Details = nullptr;
	if (EOS_Lobby_CopyLobbyDetailsHandle(Lobby, &COpt, &Details) != EOS_EResult::EOS_Success || !Details)
	{
		return false;
	}
	EOS_LobbyDetails_GetLobbyOwnerOptions OOpt = {};
	OOpt.ApiVersion = EOS_LOBBYDETAILS_GETLOBBYOWNER_API_LATEST;
	OutOwner = RixeMM::UserIdString(EOS_LobbyDetails_GetLobbyOwner(Details, &OOpt));
	EOS_LobbyDetails_GetMemberCountOptions MOpt = {};
	MOpt.ApiVersion = EOS_LOBBYDETAILS_GETMEMBERCOUNT_API_LATEST;
	OutMembers = (int32)EOS_LobbyDetails_GetMemberCount(Details, &MOpt);
	OutState = RixeMM::ReadString(Details, RixeMM::KeyState);
	OutCode = RixeMM::ReadString(Details, RixeMM::KeyMatch);
	EOS_LobbyDetails_Release(Details);
	return true;
}

void URixeMatchmakingSubsystem::SetAttributes(const FString& State, const FString& Code)
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (!Lobby || !User || LobbyId.IsEmpty())
	{
		return;
	}
	const FTCHARToUTF8 IdUtf8(*LobbyId);
	EOS_Lobby_UpdateLobbyModificationOptions ModOpt = {};
	ModOpt.ApiVersion = EOS_LOBBY_UPDATELOBBYMODIFICATION_API_LATEST;
	ModOpt.LocalUserId = User;
	ModOpt.LobbyId = IdUtf8.Get();
	EOS_HLobbyModification Mod = nullptr;
	if (EOS_Lobby_UpdateLobbyModification(Lobby, &ModOpt, &Mod) != EOS_EResult::EOS_Success || !Mod)
	{
		return;
	}
	if (!RixeMM::AddString(Mod, RixeMM::KeyState, State) || !RixeMM::AddString(Mod, RixeMM::KeyMatch, Code))
	{
		EOS_LobbyModification_Release(Mod);
		return;
	}
	EOS_Lobby_UpdateLobbyOptions Up = {};
	Up.ApiVersion = EOS_LOBBY_UPDATELOBBY_API_LATEST;
	Up.LobbyModificationHandle = Mod;
	bAttrBusy = true;
	EOS_Lobby_UpdateLobby(Lobby, &Up, new RixeMM::FWeak(this), &RixeMM::OnUpdated);
	EOS_LobbyModification_Release(Mod);
}

void URixeMatchmakingSubsystem::HandleUpdated(int32 Result)
{
	bAttrBusy = false;
	if (static_cast<EOS_EResult>(Result) != EOS_EResult::EOS_Success)
	{
		UE_LOG(LogRixeMM, Warning, TEXT("Public lobby: update failed (%s)."), *RixeMM::ResultText(Result));
		PublishedCode = TEXT("?");	// retried by the owner tick
	}
}

bool URixeMatchmakingSubsystem::Tick(float)
{
	if (LobbyId.IsEmpty() || Stage < EStage::Waiting)
	{
		return true;
	}
	FString Owner, State, Code;
	int32 Members = 0;
	if (!ReadLobby(Owner, Members, State, Code))
	{
		UE_LOG(LogRixeMM, Log, TEXT("Public lobby no longer available."));
		LobbyId.Reset();
		Stage = EStage::Idle;
		Note(TEXT("Le lobby public n'existe plus."));
		return true;
	}
	const URixeOnlineSubsystem* Online = GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>();
	if (Online && Owner.Equals(Online->GetProductUserId(), ESearchCase::IgnoreCase))
	{
		OwnerTick(Members, State);
	}
	else
	{
		MemberTick(Code);
	}
	LastMembers = Members;
	return true;
}

void URixeMatchmakingSubsystem::OwnerTick(int32 Members, const FString& State)
{
	const double Now = FPlatformTime::Seconds();
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GI->GetWorld();
	URixePrivateCodeSubsystem* Codes = GI->GetSubsystem<URixePrivateCodeSubsystem>();
	if (Stage == EStage::Waiting)
	{
		const int32 MinPlayers = FMath::Max(1, CVarRixeMMMinPlayers.GetValueOnGameThread());
		if (Members != LastMembers)
		{
			Note(FString::Printf(TEXT("Lobby public : %d/%d joueurs."), Members, (int32)RixeMM::MaxMembers));
		}
		if (Members >= MinPlayers && CountdownEnd == 0.0)
		{
			const int32 Seconds = FMath::Max(5, CVarRixeMMCountdown.GetValueOnGameThread());
			CountdownEnd = Now + Seconds;
			UE_LOG(LogRixeMM, Log, TEXT("Public lobby: countdown %d s (%d players)."), Seconds, Members);
			Note(FString::Printf(TEXT("Lancement automatique dans %d s (%d joueurs)."), Seconds, Members));
		}
		else if (Members < MinPlayers && CountdownEnd != 0.0)
		{
			CountdownEnd = 0.0;
			UE_LOG(LogRixeMM, Log, TEXT("Public lobby: countdown stopped (%d players)."), Members);
			Note(TEXT("Lancement suspendu : en attente de joueurs."));
		}
		if (Members == 1 && Now - LastMergeCheck > 6.0)
		{
			LastMergeCheck = Now;
			Find(true);	// two lone lobbies created at the same moment would otherwise wait for ever
		}
		if (CountdownEnd == 0.0 && Now - LastWaitNote > 60.0)
		{
			LastWaitNote = Now;
			Note(TEXT("Toujours en attente d'autres joueurs (/jouer quitter pour arreter)."));
		}
		if (Members >= (int32)RixeMM::MaxMembers || (CountdownEnd != 0.0 && Now >= CountdownEnd))
		{
			UE_LOG(LogRixeMM, Log, TEXT("Public lobby: launching (%d players)."), Members);
			Note(TEXT("Lancement de la partie..."));
			Stage = EStage::Launching;
			LaunchedAt = Now;
			SetAttributes(TEXT("launched"), FString());	// no longer listed
			if (World && World->GetNetMode() != NM_ListenServer)
			{
				GEngine->Exec(World, *FString::Printf(TEXT("open %s?listen"), RixeMM::PilotMap));
			}
		}
		return;
	}
	if (Stage == EStage::Launching)
	{
		if (World && World->GetNetMode() == NM_ListenServer && World->HasBegunPlay() && Codes)
		{
			if (Codes->GetCurrentCode().IsEmpty())
			{
				if (Now - LaunchedAt > 3.0)
				{
					Codes->CreateCode(30, URixePrivateCodeSubsystem::DefaultGuestSeats);
					LaunchedAt = Now;	// one request every few seconds while EOS answers
				}
			}
			else if (!bAttrBusy && PublishedCode != Codes->GetCurrentCode())
			{
				PublishedCode = Codes->GetCurrentCode();
				SetAttributes(TEXT("launched"), PublishedCode);
				Stage = EStage::Launched;
				LaunchedAt = Now;
				UE_LOG(LogRixeMM, Log, TEXT("Public lobby: match code published to the members."));
			}
		}
		return;
	}
	if (Stage == EStage::Launched && Now - LaunchedAt > 90.0)
	{
		UE_LOG(LogRixeMM, Log, TEXT("Public lobby: closing it 90 s after the launch."));
		DestroyOrLeave(true);
	}
}

void URixeMatchmakingSubsystem::MemberTick(const FString& Code)
{
	UGameInstance* GI = GetGameInstance();
	const UWorld* World = GI->GetWorld();
	URixePrivateCodeSubsystem* Codes = GI->GetSubsystem<URixePrivateCodeSubsystem>();
	if (!World || !Codes)
	{
		return;
	}
	if (World->GetNetMode() == NM_Client && !FollowedCode.IsEmpty())
	{
		UE_LOG(LogRixeMM, Log, TEXT("Public lobby: in the match, leaving the lobby."));
		DestroyOrLeave(false);
		return;
	}
	if (!Code.IsEmpty() && Code != FollowedCode && World->GetNetMode() == NM_Standalone && URixePrivateCodeSubsystem::LooksLikeCode(Code))
	{
		FollowedCode = Code;
		UE_LOG(LogRixeMM, Log, TEXT("Public lobby: the match is launched, joining it."));
		Note(TEXT("La partie se lance : connexion..."));
		const APlayerController* PC = GI->GetFirstLocalPlayerController();
		Codes->JoinWithCode(Code, PC && PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString());
	}
}

void URixeMatchmakingSubsystem::DestroyOrLeave(bool bDestroy)
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (Lobby && User && !LobbyId.IsEmpty())
	{
		const FTCHARToUTF8 IdUtf8(*LobbyId);
		if (bDestroy)
		{
			EOS_Lobby_DestroyLobbyOptions Opt = {};
			Opt.ApiVersion = EOS_LOBBY_DESTROYLOBBY_API_LATEST;
			Opt.LocalUserId = User;
			Opt.LobbyId = IdUtf8.Get();
			EOS_Lobby_DestroyLobby(Lobby, &Opt, nullptr, &RixeMM::OnDestroyed);
		}
		else
		{
			EOS_Lobby_LeaveLobbyOptions Opt = {};
			Opt.ApiVersion = EOS_LOBBY_LEAVELOBBY_API_LATEST;
			Opt.LocalUserId = User;
			Opt.LobbyId = IdUtf8.Get();
			EOS_Lobby_LeaveLobby(Lobby, &Opt, nullptr, &RixeMM::OnLeftOrDestroyed);
		}
	}
	LobbyId.Reset();
	Stage = EStage::Idle;
	CountdownEnd = 0.0;
}

void URixeMatchmakingSubsystem::Leave()
{
	if (LobbyId.IsEmpty())
	{
		Stage = EStage::Idle;
		return;
	}
	FString Owner, State, Code;
	int32 Members = 0;
	ReadLobby(Owner, Members, State, Code);
	const URixeOnlineSubsystem* Online = GetGameInstance() ? GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	// The owner of a lobby that has not launched leaves it (host migration keeps it for the others).
	DestroyOrLeave(Online && Owner.Equals(Online->GetProductUserId(), ESearchCase::IgnoreCase) && Stage >= EStage::Launched);
}

bool URixeMatchmakingSubsystem::HandleChatCommand(const FString& Msg, FString& OutNote)
{
	TArray<FString> Parts;
	Msg.TrimStartAndEnd().ParseIntoArrayWS(Parts);
	if (Parts.Num() == 0 || Parts[0].ToLower() != TEXT("/jouer"))
	{
		return false;
	}
	if (Parts.Num() > 1 && Parts[1].ToLower() == TEXT("quitter"))
	{
		const bool bWas = Stage != EStage::Idle;
		Leave();
		OutNote = bWas ? TEXT("Recherche de partie publique arretee.") : TEXT("Aucune recherche en cours.");
		return true;
	}
	if (Stage == EStage::Idle)
	{
		StartSearch(OutNote);
		return true;
	}
	FString Owner, State, Code;
	int32 Members = 0;
	ReadLobby(Owner, Members, State, Code);
	const int32 Left = CountdownEnd > 0.0 ? FMath::Max(0, (int32)(CountdownEnd - FPlatformTime::Seconds())) : -1;
	OutNote = Left >= 0 ? FString::Printf(TEXT("Lobby public : %d/%d joueurs, lancement dans %d s."), Members, (int32)RixeMM::MaxMembers, Left)
		: FString::Printf(TEXT("Lobby public : %d/%d joueurs, en attente."), Members, (int32)RixeMM::MaxMembers);
	return true;
}
