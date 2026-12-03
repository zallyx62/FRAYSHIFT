// RIXE phase 3 item 3: a group of friends that follows its leader from match to match (EOS lobby).
#include "RixePartySubsystem.h"

#include "RixeOnlineSubsystem.h"
#include "RixePrivateCodeSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "IOnlineSubsystemEOS.h"
#include "IEOSSDKManager.h"

#include "eos_lobby.h"
#include "eos_sdk.h"

DEFINE_LOG_CATEGORY_STATIC(LogRixeParty, Log, All);

namespace RixeParty
{
	using FWeak = TWeakObjectPtr<URixePartySubsystem>;
	static const char* BucketId = "rixe-party:1";
	static const char* KeyMatch = "RIXEMATCH";
	static constexpr uint32_t MaxMembers = 6;	// standard team size (DECISIONS_ONLINE_MODES_2026-12-03)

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

	static void EOS_CALL OnCreated(const EOS_Lobby_CreateLobbyCallbackInfo* D)
	{
		if (!EOS_EResult_IsOperationComplete(D->ResultCode)) { return; }
		FWeak* W = static_cast<FWeak*>(D->ClientData);
		if (URixePartySubsystem* S = W->Get()) { S->HandleCreated((int32)D->ResultCode, D->LobbyId ? FString(UTF8_TO_TCHAR(D->LobbyId)) : FString()); }
		delete W;
	}

	static void EOS_CALL OnJoined(const EOS_Lobby_JoinLobbyByIdCallbackInfo* D)
	{
		if (!EOS_EResult_IsOperationComplete(D->ResultCode)) { return; }
		FWeak* W = static_cast<FWeak*>(D->ClientData);
		if (URixePartySubsystem* S = W->Get()) { S->HandleJoined((int32)D->ResultCode, D->LobbyId ? FString(UTF8_TO_TCHAR(D->LobbyId)) : FString()); }
		delete W;
	}

	static void EOS_CALL OnUpdated(const EOS_Lobby_UpdateLobbyCallbackInfo* D)
	{
		if (!EOS_EResult_IsOperationComplete(D->ResultCode)) { return; }
		FWeak* W = static_cast<FWeak*>(D->ClientData);
		if (URixePartySubsystem* S = W->Get()) { S->HandleAttributeSet((int32)D->ResultCode); }
		delete W;
	}

	static void EOS_CALL OnUpdateReceived(const EOS_Lobby_LobbyUpdateReceivedCallbackInfo* D)
	{
		if (URixePartySubsystem* S = static_cast<FWeak*>(D->ClientData)->Get())
		{
			S->HandleUpdateReceived(D->LobbyId ? FString(UTF8_TO_TCHAR(D->LobbyId)) : FString());
		}
	}

	static void EOS_CALL OnLeft(const EOS_Lobby_LeaveLobbyCallbackInfo* D)
	{
		if (EOS_EResult_IsOperationComplete(D->ResultCode))
		{
			UE_LOG(LogRixeParty, Log, TEXT("Group left: %s."), UTF8_TO_TCHAR(EOS_EResult_ToString(D->ResultCode)));
		}
	}
}

void URixePartySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &URixePartySubsystem::Tick), 2.0f);
}

void URixePartySubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	LeaveParty();
	Super::Deinitialize();
}

void* URixePartySubsystem::LobbyHandle() const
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

void* URixePartySubsystem::LocalUser() const
{
	const URixeOnlineSubsystem* Online = GetGameInstance() ? GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	if (!Online || !Online->IsLoggedIn())
	{
		return nullptr;
	}
	const FTCHARToUTF8 Id(*Online->GetProductUserId());
	return EOS_ProductUserId_FromString(Id.Get());
}

void URixePartySubsystem::Note(const FString& Text) const
{
	URixePrivateCodeSubsystem::ShowLocalNote(GetGameInstance(), Text);
}

bool URixePartySubsystem::LooksLikeLobbyId(const FString& Id)
{
	if (Id.IsEmpty() || Id.Len() > 64)
	{
		return false;
	}
	for (const TCHAR C : Id)
	{
		if (!FChar::IsAlnum(C) && C != TEXT('-') && C != TEXT('_'))
		{
			return false;
		}
	}
	return true;
}

void URixePartySubsystem::CreateParty(FString& OutNote)
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (!Lobby || !User)
	{
		OutNote = TEXT("Groupe : connexion EOS necessaire.");
		return;
	}
	if (bBusy || IsInParty())
	{
		OutNote = IsInParty() ? TEXT("Tu es deja dans un groupe (/groupe quitter pour le quitter).") : TEXT("Groupe : operation en cours.");
		return;
	}
	bBusy = true;
	EOS_Lobby_CreateLobbyOptions Opt = {};
	Opt.ApiVersion = EOS_LOBBY_CREATELOBBY_API_LATEST;
	Opt.LocalUserId = User;
	Opt.MaxLobbyMembers = RixeParty::MaxMembers;
	Opt.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_JOINVIAPRESENCE;	// never listed in searches
	Opt.bPresenceEnabled = EOS_FALSE;
	Opt.bAllowInvites = EOS_FALSE;	// RIXE invitations go through URixeInviteSubsystem
	Opt.BucketId = RixeParty::BucketId;
	Opt.bDisableHostMigration = EOS_FALSE;	// the group survives its leader leaving
	Opt.bEnableRTCRoom = EOS_FALSE;
	Opt.bEnableJoinById = EOS_TRUE;
	EOS_Lobby_CreateLobby(Lobby, &Opt, new RixeParty::FWeak(this), &RixeParty::OnCreated);
	OutNote = TEXT("Creation du groupe...");
}

void URixePartySubsystem::HandleCreated(int32 Result, const FString& LobbyId)
{
	bBusy = false;
	if (static_cast<EOS_EResult>(Result) != EOS_EResult::EOS_Success || LobbyId.IsEmpty())
	{
		Note(FString::Printf(TEXT("Groupe : creation impossible (%s)."), *RixeParty::ResultText(Result)));
		return;
	}
	PartyId = LobbyId;
	PublishedCode.Reset();
	FollowedCode.Reset();
	RegisterNotify();
	UE_LOG(LogRixeParty, Log, TEXT("Group created (leader)."));
	Note(TEXT("Groupe cree : /inviter NOM pour inviter un ami Epic (6 joueurs max)."));
}

void URixePartySubsystem::JoinParty(const FString& LobbyId, const FString& FromName)
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (!Lobby || !User || !LooksLikeLobbyId(LobbyId) || bBusy)
	{
		Note(TEXT("Groupe : impossible de rejoindre."));
		return;
	}
	if (IsInParty())
	{
		LeaveParty();
	}
	bBusy = true;
	PendingFromName = FromName;
	const FTCHARToUTF8 IdUtf8(*LobbyId);
	EOS_Lobby_JoinLobbyByIdOptions Opt = {};
	Opt.ApiVersion = EOS_LOBBY_JOINLOBBYBYID_API_LATEST;
	Opt.LobbyId = IdUtf8.Get();
	Opt.LocalUserId = User;
	Opt.bPresenceEnabled = EOS_FALSE;
	EOS_Lobby_JoinLobbyById(Lobby, &Opt, new RixeParty::FWeak(this), &RixeParty::OnJoined);
}

void URixePartySubsystem::HandleJoined(int32 Result, const FString& LobbyId)
{
	bBusy = false;
	const EOS_EResult R = static_cast<EOS_EResult>(Result);
	if (R != EOS_EResult::EOS_Success || LobbyId.IsEmpty())
	{
		Note(R == EOS_EResult::EOS_Lobby_TooManyPlayers ? FString(TEXT("Groupe complet (6 joueurs)."))
			: FString::Printf(TEXT("Groupe introuvable ou ferme (%s)."), *RixeParty::ResultText(Result)));
		return;
	}
	PartyId = LobbyId;
	FollowedCode.Reset();
	PublishedCode.Reset();
	FString Owner, Code;
	int32 Members = 0;
	ReadParty(Owner, Members, Code);
	if (URixePrivateCodeSubsystem::IsBlockedId(GetGameInstance(), Owner))
	{
		LeaveParty();
		Note(TEXT("Tu as bloque le chef de ce groupe : groupe quitte."));
		return;
	}
	RegisterNotify();
	UE_LOG(LogRixeParty, Log, TEXT("Group joined (%d members)."), Members);
	Note(FString::Printf(TEXT("Tu as rejoint le groupe de %s (%d joueurs). Tu le suivras dans ses parties."), *PendingFromName, Members));
	HandleUpdateReceived(PartyId);	// the leader may already be in a match
}

void URixePartySubsystem::LeaveParty()
{
	if (!IsInParty())
	{
		return;
	}
	UnregisterNotify();
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (Lobby && User)
	{
		const FTCHARToUTF8 IdUtf8(*PartyId);
		EOS_Lobby_LeaveLobbyOptions Opt = {};
		Opt.ApiVersion = EOS_LOBBY_LEAVELOBBY_API_LATEST;
		Opt.LocalUserId = User;
		Opt.LobbyId = IdUtf8.Get();
		EOS_Lobby_LeaveLobby(Lobby, &Opt, nullptr, &RixeParty::OnLeft);
	}
	PartyId.Reset();
	PublishedCode.Reset();
	FollowedCode.Reset();
}

void URixePartySubsystem::RegisterNotify()
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	if (!Lobby || NotifyCtx)
	{
		return;
	}
	NotifyCtx = new RixeParty::FWeak(this);
	EOS_Lobby_AddNotifyLobbyUpdateReceivedOptions Opt = {};
	Opt.ApiVersion = EOS_LOBBY_ADDNOTIFYLOBBYUPDATERECEIVED_API_LATEST;
	UpdateNotifyId = (uint64)EOS_Lobby_AddNotifyLobbyUpdateReceived(Lobby, &Opt, NotifyCtx, &RixeParty::OnUpdateReceived);
}

void URixePartySubsystem::UnregisterNotify()
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	if (Lobby && UpdateNotifyId)
	{
		EOS_Lobby_RemoveNotifyLobbyUpdateReceived(Lobby, (EOS_NotificationId)UpdateNotifyId);
	}
	UpdateNotifyId = 0;
	delete static_cast<RixeParty::FWeak*>(NotifyCtx);
	NotifyCtx = nullptr;
}

bool URixePartySubsystem::ReadParty(FString& OutOwner, int32& OutMembers, FString& OutCode) const
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (!Lobby || !User || PartyId.IsEmpty())
	{
		return false;
	}
	const FTCHARToUTF8 IdUtf8(*PartyId);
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
	OutOwner = RixeParty::UserIdString(EOS_LobbyDetails_GetLobbyOwner(Details, &OOpt));
	EOS_LobbyDetails_GetMemberCountOptions MOpt = {};
	MOpt.ApiVersion = EOS_LOBBYDETAILS_GETMEMBERCOUNT_API_LATEST;
	OutMembers = (int32)EOS_LobbyDetails_GetMemberCount(Details, &MOpt);
	EOS_LobbyDetails_CopyAttributeByKeyOptions AOpt = {};
	AOpt.ApiVersion = EOS_LOBBYDETAILS_COPYATTRIBUTEBYKEY_API_LATEST;
	AOpt.AttrKey = RixeParty::KeyMatch;
	EOS_Lobby_Attribute* Attr = nullptr;
	OutCode.Reset();
	if (EOS_LobbyDetails_CopyAttributeByKey(Details, &AOpt, &Attr) == EOS_EResult::EOS_Success && Attr)
	{
		if (Attr->Data && Attr->Data->ValueType == EOS_EAttributeType::EOS_AT_STRING && Attr->Data->Value.AsUtf8)
		{
			OutCode = UTF8_TO_TCHAR(Attr->Data->Value.AsUtf8);
		}
		EOS_Lobby_Attribute_Release(Attr);
	}
	EOS_LobbyDetails_Release(Details);
	return true;
}

bool URixePartySubsystem::Tick(float)
{
	if (!IsInParty() || bBusy)
	{
		return true;
	}
	FString Owner, Code;
	int32 Members = 0;
	if (!ReadParty(Owner, Members, Code))
	{
		UE_LOG(LogRixeParty, Log, TEXT("Group no longer available."));
		UnregisterNotify();
		PartyId.Reset();
		Note(TEXT("Le groupe n'existe plus."));
		return true;
	}
	const URixeOnlineSubsystem* Online = GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>();
	const bool bLeader = Online && Owner.Equals(Online->GetProductUserId(), ESearchCase::IgnoreCase);
	if (bLeader)
	{
		// Leader: publish the code of the match being hosted (empty when not hosting).
		const UWorld* World = GetGameInstance()->GetWorld();
		const URixePrivateCodeSubsystem* Codes = GetGameInstance()->GetSubsystem<URixePrivateCodeSubsystem>();
		const FString Current = (World && World->GetNetMode() == NM_ListenServer && Codes) ? Codes->GetCurrentCode() : FString();
		if (Current != PublishedCode && !bPublishing)
		{
			PublishMatchCode(Current);
		}
	}
	else if (!Code.IsEmpty())
	{
		FollowLeader(Code);
	}
	return true;
}

void URixePartySubsystem::PublishMatchCode(const FString& Code)
{
	EOS_HLobby Lobby = static_cast<EOS_HLobby>(LobbyHandle());
	EOS_ProductUserId User = static_cast<EOS_ProductUserId>(LocalUser());
	if (!Lobby || !User)
	{
		return;
	}
	const FTCHARToUTF8 IdUtf8(*PartyId);
	EOS_Lobby_UpdateLobbyModificationOptions ModOpt = {};
	ModOpt.ApiVersion = EOS_LOBBY_UPDATELOBBYMODIFICATION_API_LATEST;
	ModOpt.LocalUserId = User;
	ModOpt.LobbyId = IdUtf8.Get();
	EOS_HLobbyModification Mod = nullptr;
	if (EOS_Lobby_UpdateLobbyModification(Lobby, &ModOpt, &Mod) != EOS_EResult::EOS_Success || !Mod)
	{
		return;
	}
	const FTCHARToUTF8 CodeUtf8(*Code);
	EOS_Lobby_AttributeData Data = {};
	Data.ApiVersion = EOS_LOBBY_ATTRIBUTEDATA_API_LATEST;
	Data.Key = RixeParty::KeyMatch;
	Data.Value.AsUtf8 = CodeUtf8.Get();
	Data.ValueType = EOS_EAttributeType::EOS_AT_STRING;
	EOS_LobbyModification_AddAttributeOptions AOpt = {};
	AOpt.ApiVersion = EOS_LOBBYMODIFICATION_ADDATTRIBUTE_API_LATEST;
	AOpt.Attribute = &Data;
	AOpt.Visibility = EOS_ELobbyAttributeVisibility::EOS_LAT_PUBLIC;	// members only: the group is never listed
	if (EOS_LobbyModification_AddAttribute(Mod, &AOpt) != EOS_EResult::EOS_Success)
	{
		EOS_LobbyModification_Release(Mod);
		return;
	}
	EOS_Lobby_UpdateLobbyOptions UpOpt = {};
	UpOpt.ApiVersion = EOS_LOBBY_UPDATELOBBY_API_LATEST;
	UpOpt.LobbyModificationHandle = Mod;
	bPublishing = true;
	PublishedCode = Code;
	EOS_Lobby_UpdateLobby(Lobby, &UpOpt, new RixeParty::FWeak(this), &RixeParty::OnUpdated);
	EOS_LobbyModification_Release(Mod);
	UE_LOG(LogRixeParty, Log, TEXT("Group: leader match code %s."), Code.IsEmpty() ? TEXT("cleared") : TEXT("published"));
}

void URixePartySubsystem::HandleAttributeSet(int32 Result)
{
	bPublishing = false;
	if (static_cast<EOS_EResult>(Result) != EOS_EResult::EOS_Success)
	{
		UE_LOG(LogRixeParty, Warning, TEXT("Group: publishing the match failed (%s)."), *RixeParty::ResultText(Result));
		PublishedCode = TEXT("?");	// retried on the next tick
	}
}

void URixePartySubsystem::HandleUpdateReceived(const FString& LobbyId)
{
	if (LobbyId != PartyId || bBusy)
	{
		return;
	}
	FString Owner, Code;
	int32 Members = 0;
	const URixeOnlineSubsystem* Online = GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>();
	if (ReadParty(Owner, Members, Code) && !Code.IsEmpty() && Online && !Owner.Equals(Online->GetProductUserId(), ESearchCase::IgnoreCase))
	{
		FollowLeader(Code);
	}
}

void URixePartySubsystem::FollowLeader(const FString& Code)
{
	UGameInstance* GI = GetGameInstance();
	const UWorld* World = GI ? GI->GetWorld() : nullptr;
	URixePrivateCodeSubsystem* Codes = GI ? GI->GetSubsystem<URixePrivateCodeSubsystem>() : nullptr;
	// Only a member who is not in a match follows; the same code is followed once (a failed join is not retried
	// in a loop: the next code the leader publishes is).
	if (!Codes || !World || World->GetNetMode() != NM_Standalone || Code == FollowedCode || !URixePrivateCodeSubsystem::LooksLikeCode(Code))
	{
		return;
	}
	FollowedCode = Code;
	const APlayerController* PC = GI->GetFirstLocalPlayerController();
	UE_LOG(LogRixeParty, Log, TEXT("Group: following the leader into their match."));
	Note(TEXT("Ton groupe lance une partie : connexion..."));
	Codes->JoinWithCode(Code, PC && PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString());
}

bool URixePartySubsystem::HandleChatCommand(const FString& Msg, FString& OutNote)
{
	TArray<FString> Parts;
	Msg.TrimStartAndEnd().ParseIntoArrayWS(Parts);
	if (Parts.Num() == 0 || Parts[0].ToLower() != TEXT("/groupe"))
	{
		return false;
	}
	const FString Sub = Parts.Num() > 1 ? Parts[1].ToLower() : FString();
	if (Sub == TEXT("quitter"))
	{
		if (!IsInParty())
		{
			OutNote = TEXT("Tu n'es dans aucun groupe.");
			return true;
		}
		LeaveParty();
		OutNote = TEXT("Groupe quitte.");
		return true;
	}
	if (!IsInParty())
	{
		CreateParty(OutNote);
		return true;
	}
	FString Owner, Code;
	int32 Members = 0;
	ReadParty(Owner, Members, Code);
	const URixeOnlineSubsystem* Online = GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>();
	const bool bLeader = Online && Owner.Equals(Online->GetProductUserId(), ESearchCase::IgnoreCase);
	OutNote = FString::Printf(TEXT("Groupe : %d/%d joueurs, %s%s. /groupe quitter pour partir."), Members, (int32)RixeParty::MaxMembers,
		bLeader ? TEXT("tu es le chef") : TEXT("tu suis le chef"), Code.IsEmpty() ? TEXT("") : TEXT(", partie en cours"));
	return true;
}
