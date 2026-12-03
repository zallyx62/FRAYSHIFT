// RIXE phase 3: optional Epic account sign-in, friends and presence (DECISIONS_ONLINE_MODES_2026-12-03.md section 1).
#include "RixeEpicAccountSubsystem.h"

#include "RixeOnlineSubsystem.h"
#include "RixePrivateCodeSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "IOnlineSubsystemEOS.h"
#include "IEOSSDKManager.h"

#include "eos_auth.h"
#include "eos_connect.h"
#include "eos_friends.h"
#include "eos_presence.h"
#include "eos_sdk.h"
#include "eos_ui.h"
#include "eos_userinfo.h"

DEFINE_LOG_CATEGORY_STATIC(LogRixeEpic, Log, All);

static TAutoConsoleVariable<FString> CVarRixeEpicDevAuth(
	TEXT("rixe.eos.EpicDevAuth"), TEXT(""),
	TEXT("Development only: \"host:port|credential\" of the EOS Developer Authentication Tool. When set, /epic signs in ")
	TEXT("with that tool instead of the Epic account portal. Empty (default): account portal."));

namespace RixeEpicPrefs
{
	// Saved/RixeEpic.txt, one "key=0|1" per line. A plain file: a [RIXE.Epic] section written to
	// GameUserSettings.ini was not read back at the next start of the packaged game (SUIVI section 70).
	static FString File()
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("RixeEpic.txt"));
	}

	static bool Get(const TCHAR* Key, bool bDefault)
	{
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *File());
		const FString Prefix = FString(Key) + TEXT("=");
		for (const FString& Line : Lines)
		{
			if (Line.StartsWith(Prefix))
			{
				return Line.RightChop(Prefix.Len()).TrimStartAndEnd() == TEXT("1");
			}
		}
		return bDefault;
	}

	static void Set(const TCHAR* Key, bool bValue)
	{
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines, *File());
		const FString Prefix = FString(Key) + TEXT("=");
		Lines.RemoveAll([&Prefix](const FString& Line) { return Line.StartsWith(Prefix) || Line.TrimStartAndEnd().IsEmpty(); });
		Lines.Add(Prefix + (bValue ? TEXT("1") : TEXT("0")));
		FFileHelper::SaveStringArrayToFile(Lines, *File());
	}
}

namespace RixeEpic
{
	using FWeak = TWeakObjectPtr<URixeEpicAccountSubsystem>;

	struct FAuthCtx
	{
		FWeak Sub;
		bool bPersistent = false;
	};

	struct FFriendCtx
	{
		FWeak Sub;
		FString FriendId;
	};

	static FString AccountString(EOS_EpicAccountId Id)
	{
		char Buffer[EOS_EPICACCOUNTID_MAX_LENGTH + 1] = {};
		int32_t Len = sizeof(Buffer);
		return (Id && EOS_EpicAccountId_ToString(Id, Buffer, &Len) == EOS_EResult::EOS_Success) ? FString(UTF8_TO_TCHAR(Buffer)) : FString();
	}

	static EOS_EpicAccountId AccountId(const FString& Id)
	{
		const FTCHARToUTF8 Utf8(*Id);
		return EOS_EpicAccountId_FromString(Utf8.Get());
	}

	static FString ResultString(int32 Code)
	{
		return UTF8_TO_TCHAR(EOS_EResult_ToString(static_cast<EOS_EResult>(Code)));
	}

	static void EOS_CALL OnAuthLogin(const EOS_Auth_LoginCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;
		}
		FAuthCtx* Ctx = static_cast<FAuthCtx*>(Data->ClientData);
		if (URixeEpicAccountSubsystem* Sub = Ctx->Sub.Get())
		{
			Sub->HandleAuthLogin(static_cast<int32>(Data->ResultCode), Data->LocalUserId, Ctx->bPersistent);
		}
		delete Ctx;
	}

	static void EOS_CALL OnLinkLogin(const EOS_Connect_LoginCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;
		}
		FWeak* Weak = static_cast<FWeak*>(Data->ClientData);
		if (URixeEpicAccountSubsystem* Sub = Weak->Get())
		{
			Sub->HandleLinkLogin(static_cast<int32>(Data->ResultCode), Data->LocalUserId, Data->ContinuanceToken);
		}
		delete Weak;
	}

	static void EOS_CALL OnLinked(const EOS_Connect_LinkAccountCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;
		}
		FWeak* Weak = static_cast<FWeak*>(Data->ClientData);
		if (URixeEpicAccountSubsystem* Sub = Weak->Get())
		{
			Sub->HandleLinked(static_cast<int32>(Data->ResultCode));
		}
		delete Weak;
	}

	static void EOS_CALL OnFriendsQueried(const EOS_Friends_QueryFriendsCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;
		}
		FWeak* Weak = static_cast<FWeak*>(Data->ClientData);
		if (URixeEpicAccountSubsystem* Sub = Weak->Get())
		{
			Sub->HandleFriendsQueried(static_cast<int32>(Data->ResultCode));
		}
		delete Weak;
	}

	static void EOS_CALL OnUserInfo(const EOS_UserInfo_QueryUserInfoCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;
		}
		FFriendCtx* Ctx = static_cast<FFriendCtx*>(Data->ClientData);
		if (URixeEpicAccountSubsystem* Sub = Ctx->Sub.Get())
		{
			Sub->HandleFriendInfo(Ctx->FriendId);
		}
		delete Ctx;
	}

	static void EOS_CALL OnPresenceQueried(const EOS_Presence_QueryPresenceCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;
		}
		FFriendCtx* Ctx = static_cast<FFriendCtx*>(Data->ClientData);
		if (URixeEpicAccountSubsystem* Sub = Ctx->Sub.Get())
		{
			Sub->HandleFriendInfo(Ctx->FriendId);
		}
		delete Ctx;
	}

	static void EOS_CALL OnPresenceSet(const EOS_Presence_SetPresenceCallbackInfo* Data)
	{
		if (EOS_EResult_IsOperationComplete(Data->ResultCode) && Data->ResultCode != EOS_EResult::EOS_Success)
		{
			UE_LOG(LogRixeEpic, Warning, TEXT("Epic presence update failed (%s)."), *ResultString(static_cast<int32>(Data->ResultCode)));
		}
	}

	// Notifications share one context that lives until UnregisterNotifies().
	static void EOS_CALL OnFriendsUpdate(const EOS_Friends_OnFriendsUpdateInfo* Data)
	{
		if (URixeEpicAccountSubsystem* Sub = static_cast<FWeak*>(Data->ClientData)->Get())
		{
			Sub->RefreshFriends();
		}
	}

	static void EOS_CALL OnPresenceChanged(const EOS_Presence_PresenceChangedCallbackInfo* Data)
	{
		if (URixeEpicAccountSubsystem* Sub = static_cast<FWeak*>(Data->ClientData)->Get())
		{
			Sub->HandleFriendInfo(AccountString(Data->PresenceUserId));
		}
	}

	static void EOS_CALL OnJoinAccepted(const EOS_Presence_JoinGameAcceptedCallbackInfo* Data)
	{
		URixeEpicAccountSubsystem* Sub = static_cast<FWeak*>(Data->ClientData)->Get();
		if (Sub)
		{
			Sub->HandleJoinAccepted(Data->JoinInfo ? FString(UTF8_TO_TCHAR(Data->JoinInfo)) : FString());
			Sub->AcknowledgeUiEvent(static_cast<uint64>(Data->UiEventId));
		}
	}
}

void URixeEpicAccountSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bShareCode = RixeEpicPrefs::Get(TEXT("share_code_with_friends"), true);
}

void URixeEpicAccountSubsystem::Deinitialize()
{
	if (PresenceTicker.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(PresenceTicker);
		PresenceTicker.Reset();
	}
	UnregisterNotifies();
	Super::Deinitialize();
}

void* URixeEpicAccountSubsystem::Platform() const
{
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	IOnlineSubsystem* OSS = World ? Online::GetSubsystem(World, FName(TEXT("EOS"))) : IOnlineSubsystem::Get(FName(TEXT("EOS")));
	if (!OSS)
	{
		return nullptr;
	}
	IEOSPlatformHandlePtr Handle = static_cast<IOnlineSubsystemEOS*>(OSS)->GetEOSPlatformHandle();
	return Handle.IsValid() ? static_cast<void*>(static_cast<EOS_HPlatform>(*Handle)) : nullptr;
}

bool URixeEpicAccountSubsystem::IsPreferred()
{
	return RixeEpicPrefs::Get(TEXT("use_epic_account"), false);
}

void URixeEpicAccountSubsystem::SetPreferred(bool bUse)
{
	RixeEpicPrefs::Set(TEXT("use_epic_account"), bUse);
}

FString URixeEpicAccountSubsystem::Redact(const FString& Id)
{
	return Id.Len() > 6 ? Id.Left(3) + TEXT("...") + Id.Right(3) : TEXT("?");
}

void URixeEpicAccountSubsystem::SignIn()
{
	if (State == ERixeEpicState::SigningIn)
	{
		return;
	}
	if (State == ERixeEpicState::SignedIn)
	{
		OnSignInComplete.Broadcast(true, FString::Printf(TEXT("Deja connecte avec le compte Epic %s."), *DisplayName));
		return;
	}
	if (!Platform())
	{
		State = ERixeEpicState::Unavailable;
		OnSignInComplete.Broadcast(false, TEXT("Compte Epic indisponible : EOS n'est pas actif (mode LAN/direct)."));
		return;
	}
	bInteractive = true;
	StartAuthLogin(true);
}

void URixeEpicAccountSubsystem::SilentSignIn(TFunction<void(bool, const FString&)> Done)
{
	if (State != ERixeEpicState::SignedOut || !Platform())
	{
		Done(false, FString());
		return;
	}
	SilentDone = MoveTemp(Done);
	bInteractive = false;
	StartAuthLogin(true);
}

void URixeEpicAccountSubsystem::StartAuthLogin(bool bPersistent)
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HAuth Auth = P ? EOS_Platform_GetAuthInterface(P) : nullptr;
	if (!Auth)
	{
		FinishSignIn(false, TEXT("Compte Epic indisponible."));
		return;
	}
	State = ERixeEpicState::SigningIn;

	FString Host, Cred;
	const FString Dev = CVarRixeEpicDevAuth.GetValueOnGameThread();
	const bool bDev = !bPersistent && Dev.Split(TEXT("|"), &Host, &Cred) && !Host.IsEmpty() && !Cred.IsEmpty();
	const FTCHARToUTF8 HostUtf8(*Host);
	const FTCHARToUTF8 CredUtf8(*Cred);

	EOS_Auth_Credentials Credentials = {};
	Credentials.ApiVersion = EOS_AUTH_CREDENTIALS_API_LATEST;
	Credentials.Id = bDev ? HostUtf8.Get() : nullptr;
	Credentials.Token = bDev ? CredUtf8.Get() : nullptr;
	Credentials.Type = bPersistent ? EOS_ELoginCredentialType::EOS_LCT_PersistentAuth
		: (bDev ? EOS_ELoginCredentialType::EOS_LCT_Developer : EOS_ELoginCredentialType::EOS_LCT_AccountPortal);

	EOS_Auth_LoginOptions Options = {};
	Options.ApiVersion = EOS_AUTH_LOGIN_API_LATEST;
	Options.Credentials = &Credentials;
	Options.ScopeFlags = static_cast<EOS_EAuthScopeFlags>(static_cast<int32>(EOS_EAuthScopeFlags::EOS_AS_BasicProfile)
		| static_cast<int32>(EOS_EAuthScopeFlags::EOS_AS_FriendsList) | static_cast<int32>(EOS_EAuthScopeFlags::EOS_AS_Presence));

	UE_LOG(LogRixeEpic, Log, TEXT("Epic sign-in: %s."), bPersistent ? TEXT("stored token") : (bDev ? TEXT("developer tool") : TEXT("account portal")));
	EOS_Auth_Login(Auth, &Options, new RixeEpic::FAuthCtx{ RixeEpic::FWeak(this), bPersistent }, &RixeEpic::OnAuthLogin);
}

void URixeEpicAccountSubsystem::HandleAuthLogin(int32 ResultCode, void* AccountId, bool bPersistentAttempt)
{
	const EOS_EResult Result = static_cast<EOS_EResult>(ResultCode);
	if (Result == EOS_EResult::EOS_Success && AccountId)
	{
		EpicAccountId = RixeEpic::AccountString(static_cast<EOS_EpicAccountId>(AccountId));
		UE_LOG(LogRixeEpic, Log, TEXT("Epic sign-in OK, account %s."), *Redact(EpicAccountId));
		if (!bInteractive)
		{
			// Start-up: the caller logs EOS Connect in with this Epic ID token.
			const FString Jwt = CopyEpicIdToken();
			FinishSignIn(!Jwt.IsEmpty(), Jwt.IsEmpty() ? TEXT("Jeton Epic indisponible.") : TEXT("Compte Epic connecte."));
			return;
		}
		LinkToProductUser();
		return;
	}

	UE_LOG(LogRixeEpic, Log, TEXT("Epic sign-in (%s) failed: %s."), bPersistentAttempt ? TEXT("stored token") : TEXT("interactive"),
		*RixeEpic::ResultString(ResultCode));
	if (bPersistentAttempt && Result != EOS_EResult::EOS_NoConnection && Result != EOS_EResult::EOS_TimedOut)
	{
		// A rejected stored token is useless: delete it so the next start does not retry it.
		EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
		if (EOS_HAuth Auth = P ? EOS_Platform_GetAuthInterface(P) : nullptr)
		{
			EOS_Auth_DeletePersistentAuthOptions Del = {};
			Del.ApiVersion = EOS_AUTH_DELETEPERSISTENTAUTH_API_LATEST;
			Del.RefreshToken = nullptr;
			EOS_Auth_DeletePersistentAuth(Auth, &Del, nullptr, [](const EOS_Auth_DeletePersistentAuthCallbackInfo*) {});
		}
	}
	if (bPersistentAttempt && bInteractive)
	{
		StartAuthLogin(false);
		return;
	}
	FinishSignIn(false, Result == EOS_EResult::EOS_Canceled
		? TEXT("Connexion Epic annulee : tu restes en mode sans compte.")
		: FString::Printf(TEXT("Connexion Epic impossible (%s) : tu restes en mode sans compte."), *RixeEpic::ResultString(ResultCode)));
}

FString URixeEpicAccountSubsystem::CopyEpicIdToken() const
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HAuth Auth = P ? EOS_Platform_GetAuthInterface(P) : nullptr;
	if (!Auth || EpicAccountId.IsEmpty())
	{
		return FString();
	}
	EOS_Auth_CopyIdTokenOptions Options = {};
	Options.ApiVersion = EOS_AUTH_COPYIDTOKEN_API_LATEST;
	Options.AccountId = RixeEpic::AccountId(EpicAccountId);
	EOS_Auth_IdToken* Token = nullptr;
	FString Jwt;
	if (EOS_Auth_CopyIdToken(Auth, &Options, &Token) == EOS_EResult::EOS_Success && Token)
	{
		Jwt = UTF8_TO_TCHAR(Token->JsonWebToken);
		EOS_Auth_IdToken_Release(Token);
	}
	return Jwt;
}

void URixeEpicAccountSubsystem::LinkToProductUser()
{
	URixeOnlineSubsystem* Online = GetGameInstance() ? GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HConnect Connect = P ? EOS_Platform_GetConnectInterface(P) : nullptr;
	const FString Jwt = CopyEpicIdToken();
	if (!Online || !Online->IsLoggedIn() || !Connect || Jwt.IsEmpty())
	{
		// No anonymous identity to keep: the Epic account becomes the identity from the next start.
		FinishSignIn(true, TEXT("Compte Epic connecte. Il sera aussi ton identite RIXE au prochain demarrage."));
		return;
	}
	const FTCHARToUTF8 JwtUtf8(*Jwt);
	EOS_Connect_Credentials Credentials = {};
	Credentials.ApiVersion = EOS_CONNECT_CREDENTIALS_API_LATEST;
	Credentials.Token = JwtUtf8.Get();
	Credentials.Type = EOS_EExternalCredentialType::EOS_ECT_EPIC_ID_TOKEN;

	EOS_Connect_LoginOptions Options = {};
	Options.ApiVersion = EOS_CONNECT_LOGIN_API_LATEST;
	Options.Credentials = &Credentials;
	Options.UserLoginInfo = nullptr;
	EOS_Connect_Login(Connect, &Options, new RixeEpic::FWeak(this), &RixeEpic::OnLinkLogin);
}

void URixeEpicAccountSubsystem::HandleLinkLogin(int32 ResultCode, void* ProductUser, void* ContinuanceToken)
{
	const EOS_EResult Result = static_cast<EOS_EResult>(ResultCode);
	URixeOnlineSubsystem* Online = GetGameInstance() ? GetGameInstance()->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HConnect Connect = P ? EOS_Platform_GetConnectInterface(P) : nullptr;

	if (Result == EOS_EResult::EOS_InvalidUser && ContinuanceToken && Online && Online->IsLoggedIn() && Connect)
	{
		// First Epic sign-in for this player: attach the Epic account to the current (anonymous) product user.
		const FTCHARToUTF8 IdUtf8(*Online->GetProductUserId());
		EOS_Connect_LinkAccountOptions Options = {};
		Options.ApiVersion = EOS_CONNECT_LINKACCOUNT_API_LATEST;
		Options.LocalUserId = EOS_ProductUserId_FromString(IdUtf8.Get());
		Options.ContinuanceToken = static_cast<EOS_ContinuanceToken>(ContinuanceToken);
		EOS_Connect_LinkAccount(Connect, &Options, new RixeEpic::FWeak(this), &RixeEpic::OnLinked);
		return;
	}
	if (Result == EOS_EResult::EOS_Success && ProductUser)
	{
		char Buffer[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
		int32_t Len = sizeof(Buffer);
		const FString Linked = EOS_ProductUserId_ToString(static_cast<EOS_ProductUserId>(ProductUser), Buffer, &Len) == EOS_EResult::EOS_Success
			? FString(UTF8_TO_TCHAR(Buffer)) : FString();
		if (Online && Linked.Equals(Online->GetProductUserId(), ESearchCase::IgnoreCase))
		{
			FinishSignIn(true, TEXT("Compte Epic connecte (deja lie a ton profil RIXE)."));
			return;
		}
		// The Epic account already has its own product user: keep this session's identity, use it from the next start.
		if (Connect)
		{
			EOS_Connect_LogoutOptions Out = {};
			Out.ApiVersion = EOS_CONNECT_LOGOUT_API_LATEST;
			Out.LocalUserId = static_cast<EOS_ProductUserId>(ProductUser);
			EOS_Connect_Logout(Connect, &Out, nullptr, [](const EOS_Connect_LogoutCallbackInfo*) {});
		}
		FinishSignIn(true, TEXT("Compte Epic connecte. Il a deja un profil RIXE : il sera utilise au prochain demarrage."));
		return;
	}
	FinishSignIn(true, FString::Printf(TEXT("Compte Epic connecte (liaison au profil RIXE impossible : %s)."), *RixeEpic::ResultString(ResultCode)));
}

void URixeEpicAccountSubsystem::HandleLinked(int32 ResultCode)
{
	const bool bOk = static_cast<EOS_EResult>(ResultCode) == EOS_EResult::EOS_Success;
	UE_LOG(LogRixeEpic, Log, TEXT("Epic account link to the product user: %s."), *RixeEpic::ResultString(ResultCode));
	FinishSignIn(true, bOk ? TEXT("Compte Epic connecte et lie a ton profil RIXE.")
		: FString::Printf(TEXT("Compte Epic connecte (liaison au profil RIXE impossible : %s)."), *RixeEpic::ResultString(ResultCode)));
}

void URixeEpicAccountSubsystem::FinishSignIn(bool bSuccess, const FString& Message)
{
	State = bSuccess ? ERixeEpicState::SignedIn : ERixeEpicState::SignedOut;
	if (bSuccess)
	{
		SetPreferred(true);
		RegisterNotifies();
		SentRichText.Reset();
		SentJoinInfo.Reset();
		if (!PresenceTicker.IsValid())
		{
			PresenceTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
			{
				OnPresenceTick();
				return true;
			}), 5.0f);
		}
		HandleFriendInfo(EpicAccountId);	// own display name
		RefreshFriends();
		UpdatePresence();
	}
	else
	{
		EpicAccountId.Reset();
	}
	UE_LOG(LogRixeEpic, Log, TEXT("Epic account: %s"), *Message);
	if (bInteractive)
	{
		URixePrivateCodeSubsystem::ShowLocalNote(GetGameInstance(), Message);	// the result arrives after the /epic note
	}
	if (SilentDone)
	{
		TFunction<void(bool, const FString&)> Done = MoveTemp(SilentDone);
		SilentDone = nullptr;
		Done(bSuccess, bSuccess ? CopyEpicIdToken() : FString());
	}
	OnSignInComplete.Broadcast(bSuccess, Message);
}

void URixeEpicAccountSubsystem::SignOut()
{
	SetPreferred(false);
	if (PresenceTicker.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(PresenceTicker);
		PresenceTicker.Reset();
	}
	UnregisterNotifies();
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HAuth Auth = P ? EOS_Platform_GetAuthInterface(P) : nullptr;
	if (Auth)
	{
		if (!EpicAccountId.IsEmpty())
		{
			EOS_Auth_LogoutOptions Out = {};
			Out.ApiVersion = EOS_AUTH_LOGOUT_API_LATEST;
			Out.LocalUserId = RixeEpic::AccountId(EpicAccountId);
			EOS_Auth_Logout(Auth, &Out, nullptr, [](const EOS_Auth_LogoutCallbackInfo*) {});
		}
		EOS_Auth_DeletePersistentAuthOptions Del = {};
		Del.ApiVersion = EOS_AUTH_DELETEPERSISTENTAUTH_API_LATEST;
		Del.RefreshToken = nullptr;
		EOS_Auth_DeletePersistentAuth(Auth, &Del, nullptr, [](const EOS_Auth_DeletePersistentAuthCallbackInfo*) {});
	}
	State = ERixeEpicState::SignedOut;
	EpicAccountId.Reset();
	DisplayName.Reset();
	bSelfInfoQueried = false;
	Friends.Reset();
	OnFriendsChanged.Broadcast();
	UE_LOG(LogRixeEpic, Log, TEXT("Epic account: signed out; the anonymous identity is used from now on."));
}

void URixeEpicAccountSubsystem::RegisterNotifies()
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	if (!P || NotifyCtx)
	{
		return;
	}
	NotifyCtx = new RixeEpic::FWeak(this);
	if (EOS_HFriends FriendsH = EOS_Platform_GetFriendsInterface(P))
	{
		EOS_Friends_AddNotifyFriendsUpdateOptions O = {};
		O.ApiVersion = EOS_FRIENDS_ADDNOTIFYFRIENDSUPDATE_API_LATEST;
		FriendsNotifyId = EOS_Friends_AddNotifyFriendsUpdate(FriendsH, &O, NotifyCtx, &RixeEpic::OnFriendsUpdate);
	}
	if (EOS_HPresence Presence = EOS_Platform_GetPresenceInterface(P))
	{
		EOS_Presence_AddNotifyOnPresenceChangedOptions O = {};
		O.ApiVersion = EOS_PRESENCE_ADDNOTIFYONPRESENCECHANGED_API_LATEST;
		PresenceNotifyId = EOS_Presence_AddNotifyOnPresenceChanged(Presence, &O, NotifyCtx, &RixeEpic::OnPresenceChanged);

		EOS_Presence_AddNotifyJoinGameAcceptedOptions J = {};
		J.ApiVersion = EOS_PRESENCE_ADDNOTIFYJOINGAMEACCEPTED_API_LATEST;
		JoinAcceptedNotifyId = EOS_Presence_AddNotifyJoinGameAccepted(Presence, &J, NotifyCtx, &RixeEpic::OnJoinAccepted);
	}
}

void URixeEpicAccountSubsystem::UnregisterNotifies()
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	if (P)
	{
		if (EOS_HFriends FriendsH = EOS_Platform_GetFriendsInterface(P); FriendsH && FriendsNotifyId)
		{
			EOS_Friends_RemoveNotifyFriendsUpdate(FriendsH, FriendsNotifyId);
		}
		if (EOS_HPresence Presence = EOS_Platform_GetPresenceInterface(P))
		{
			if (PresenceNotifyId)
			{
				EOS_Presence_RemoveNotifyOnPresenceChanged(Presence, PresenceNotifyId);
			}
			if (JoinAcceptedNotifyId)
			{
				EOS_Presence_RemoveNotifyJoinGameAccepted(Presence, JoinAcceptedNotifyId);
			}
		}
	}
	FriendsNotifyId = PresenceNotifyId = JoinAcceptedNotifyId = 0;
	// Without a platform the notifications died with it; the context is freed in both cases.
	delete static_cast<RixeEpic::FWeak*>(NotifyCtx);
	NotifyCtx = nullptr;
}

void URixeEpicAccountSubsystem::RefreshFriends()
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HFriends FriendsH = P ? EOS_Platform_GetFriendsInterface(P) : nullptr;
	if (!FriendsH || State != ERixeEpicState::SignedIn)
	{
		return;
	}
	EOS_Friends_QueryFriendsOptions O = {};
	O.ApiVersion = EOS_FRIENDS_QUERYFRIENDS_API_LATEST;
	O.LocalUserId = RixeEpic::AccountId(EpicAccountId);
	EOS_Friends_QueryFriends(FriendsH, &O, new RixeEpic::FWeak(this), &RixeEpic::OnFriendsQueried);
}

void URixeEpicAccountSubsystem::HandleFriendsQueried(int32 ResultCode)
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HFriends FriendsH = P ? EOS_Platform_GetFriendsInterface(P) : nullptr;
	if (static_cast<EOS_EResult>(ResultCode) != EOS_EResult::EOS_Success || !FriendsH || State != ERixeEpicState::SignedIn)
	{
		UE_LOG(LogRixeEpic, Warning, TEXT("Epic friends list unavailable (%s)."), *RixeEpic::ResultString(ResultCode));
		return;
	}
	const EOS_EpicAccountId Local = RixeEpic::AccountId(EpicAccountId);
	EOS_Friends_GetFriendsCountOptions C = {};
	C.ApiVersion = EOS_FRIENDS_GETFRIENDSCOUNT_API_LATEST;
	C.LocalUserId = Local;
	const int32 Count = EOS_Friends_GetFriendsCount(FriendsH, &C);

	TArray<FRixeEpicFriend> Next;
	for (int32 i = 0; i < Count; ++i)
	{
		EOS_Friends_GetFriendAtIndexOptions A = {};
		A.ApiVersion = EOS_FRIENDS_GETFRIENDATINDEX_API_LATEST;
		A.LocalUserId = Local;
		A.Index = i;
		const EOS_EpicAccountId FriendId = EOS_Friends_GetFriendAtIndex(FriendsH, &A);
		EOS_Friends_GetStatusOptions S = {};
		S.ApiVersion = EOS_FRIENDS_GETSTATUS_API_LATEST;
		S.LocalUserId = Local;
		S.TargetUserId = FriendId;
		if (!FriendId || EOS_Friends_GetStatus(FriendsH, &S) != EOS_EFriendsStatus::EOS_FS_Friends)
		{
			continue;	// pending invitations are not friends yet
		}
		FRixeEpicFriend F;
		F.AccountId = RixeEpic::AccountString(FriendId);
		if (const FRixeEpicFriend* Old = Friends.FindByPredicate([&F](const FRixeEpicFriend& X) { return X.AccountId == F.AccountId; }))
		{
			F = *Old;
		}
		Next.Add(F);
	}
	Friends = MoveTemp(Next);
	UE_LOG(LogRixeEpic, Log, TEXT("Epic friends: %d."), Friends.Num());

	EOS_HUserInfo UserInfo = EOS_Platform_GetUserInfoInterface(P);
	EOS_HPresence Presence = EOS_Platform_GetPresenceInterface(P);
	for (const FRixeEpicFriend& F : Friends)
	{
		const EOS_EpicAccountId Target = RixeEpic::AccountId(F.AccountId);
		if (UserInfo)
		{
			EOS_UserInfo_QueryUserInfoOptions Q = {};
			Q.ApiVersion = EOS_USERINFO_QUERYUSERINFO_API_LATEST;
			Q.LocalUserId = Local;
			Q.TargetUserId = Target;
			EOS_UserInfo_QueryUserInfo(UserInfo, &Q, new RixeEpic::FFriendCtx{ RixeEpic::FWeak(this), F.AccountId }, &RixeEpic::OnUserInfo);
		}
		if (Presence)
		{
			EOS_Presence_QueryPresenceOptions Q = {};
			Q.ApiVersion = EOS_PRESENCE_QUERYPRESENCE_API_LATEST;
			Q.LocalUserId = Local;
			Q.TargetUserId = Target;
			EOS_Presence_QueryPresence(Presence, &Q, new RixeEpic::FFriendCtx{ RixeEpic::FWeak(this), F.AccountId }, &RixeEpic::OnPresenceQueried);
		}
	}
	OnFriendsChanged.Broadcast();
}

void URixeEpicAccountSubsystem::HandleFriendInfo(const FString& FriendId)
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	if (!P || FriendId.IsEmpty() || EpicAccountId.IsEmpty())
	{
		return;
	}
	const EOS_EpicAccountId Local = RixeEpic::AccountId(EpicAccountId);
	const EOS_EpicAccountId Target = RixeEpic::AccountId(FriendId);

	FString Name;
	if (EOS_HUserInfo UserInfo = EOS_Platform_GetUserInfoInterface(P))
	{
		EOS_UserInfo_CopyUserInfoOptions O = {};
		O.ApiVersion = EOS_USERINFO_COPYUSERINFO_API_LATEST;
		O.LocalUserId = Local;
		O.TargetUserId = Target;
		EOS_UserInfo* Info = nullptr;
		if (EOS_UserInfo_CopyUserInfo(UserInfo, &O, &Info) == EOS_EResult::EOS_Success && Info)
		{
			Name = Info->DisplayName ? UTF8_TO_TCHAR(Info->DisplayName) : TEXT("");
			EOS_UserInfo_Release(Info);
		}
		else if (FriendId == EpicAccountId && !bSelfInfoQueried)
		{
			bSelfInfoQueried = true;	// once: the callback comes back here
			EOS_UserInfo_QueryUserInfoOptions Q = {};
			Q.ApiVersion = EOS_USERINFO_QUERYUSERINFO_API_LATEST;
			Q.LocalUserId = Local;
			Q.TargetUserId = Target;
			EOS_UserInfo_QueryUserInfo(UserInfo, &Q, new RixeEpic::FFriendCtx{ RixeEpic::FWeak(this), FriendId }, &RixeEpic::OnUserInfo);
		}
	}
	if (FriendId == EpicAccountId)
	{
		if (!Name.IsEmpty())
		{
			DisplayName = Name;
		}
		return;
	}

	FRixeEpicFriend* F = Friends.FindByPredicate([&FriendId](const FRixeEpicFriend& X) { return X.AccountId == FriendId; });
	if (!F)
	{
		return;
	}
	if (!Name.IsEmpty())
	{
		F->DisplayName = Name;
	}
	if (EOS_HPresence Presence = EOS_Platform_GetPresenceInterface(P))
	{
		EOS_Presence_CopyPresenceOptions O = {};
		O.ApiVersion = EOS_PRESENCE_COPYPRESENCE_API_LATEST;
		O.LocalUserId = Local;
		O.TargetUserId = Target;
		EOS_Presence_Info* Info = nullptr;
		if (EOS_Presence_CopyPresence(Presence, &O, &Info) == EOS_EResult::EOS_Success && Info)
		{
			F->bOnline = Info->Status != EOS_Presence_EStatus::EOS_PS_Offline;
			F->Status = Info->RichText ? FString(UTF8_TO_TCHAR(Info->RichText)).Left(80) : FString();
			EOS_Presence_Info_Release(Info);
		}
		char Join[EOS_PRESENCEMODIFICATION_JOININFO_MAX_LENGTH + 1] = {};
		int32_t Len = sizeof(Join);
		EOS_Presence_GetJoinInfoOptions J = {};
		J.ApiVersion = EOS_PRESENCE_GETJOININFO_API_LATEST;
		J.LocalUserId = Local;
		J.TargetUserId = Target;
		F->bJoinable = EOS_Presence_GetJoinInfo(Presence, &J, Join, &Len) == EOS_EResult::EOS_Success
			&& URixePrivateCodeSubsystem::LooksLikeCode(UTF8_TO_TCHAR(Join));
	}
	OnFriendsChanged.Broadcast();
}

void URixeEpicAccountSubsystem::OnPresenceTick()
{
	if (State == ERixeEpicState::SignedIn)
	{
		UpdatePresence();
	}
}

void URixeEpicAccountSubsystem::UpdatePresence()
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HPresence Presence = P ? EOS_Platform_GetPresenceInterface(P) : nullptr;
	UGameInstance* GI = GetGameInstance();
	const UWorld* World = GI ? GI->GetWorld() : nullptr;
	if (!Presence || !World || State != ERixeEpicState::SignedIn)
	{
		return;
	}
	const ENetMode Mode = World->GetNetMode();
	const FString Rich = (Mode == NM_Client || Mode == NM_ListenServer) ? TEXT("RIXE : en partie") : TEXT("RIXE : au menu");
	FString JoinInfo;
	if (Mode == NM_ListenServer && bShareCode)
	{
		if (const URixePrivateCodeSubsystem* Codes = GI->GetSubsystem<URixePrivateCodeSubsystem>())
		{
			JoinInfo = Codes->GetCurrentCode();
		}
	}
	if (Rich == SentRichText && JoinInfo == SentJoinInfo)
	{
		return;
	}

	EOS_Presence_CreatePresenceModificationOptions C = {};
	C.ApiVersion = EOS_PRESENCE_CREATEPRESENCEMODIFICATION_API_LATEST;
	C.LocalUserId = RixeEpic::AccountId(EpicAccountId);
	EOS_HPresenceModification Mod = nullptr;
	if (EOS_Presence_CreatePresenceModification(Presence, &C, &Mod) != EOS_EResult::EOS_Success || !Mod)
	{
		return;
	}
	const FTCHARToUTF8 RichUtf8(*Rich);
	const FTCHARToUTF8 JoinUtf8(*JoinInfo);
	EOS_PresenceModification_SetStatusOptions S = {};
	S.ApiVersion = EOS_PRESENCEMODIFICATION_SETSTATUS_API_LATEST;
	S.Status = EOS_Presence_EStatus::EOS_PS_Online;
	EOS_PresenceModification_SetStatus(Mod, &S);
	EOS_PresenceModification_SetRawRichTextOptions R = {};
	R.ApiVersion = EOS_PRESENCEMODIFICATION_SETRAWRICHTEXT_API_LATEST;
	R.RichText = RichUtf8.Get();
	EOS_PresenceModification_SetRawRichText(Mod, &R);
	EOS_PresenceModification_SetJoinInfoOptions J = {};
	J.ApiVersion = EOS_PRESENCEMODIFICATION_SETJOININFO_API_LATEST;
	J.JoinInfo = JoinInfo.IsEmpty() ? nullptr : JoinUtf8.Get();	// null clears it
	EOS_PresenceModification_SetJoinInfo(Mod, &J);

	EOS_Presence_SetPresenceOptions O = {};
	O.ApiVersion = EOS_PRESENCE_SETPRESENCE_API_LATEST;
	O.LocalUserId = C.LocalUserId;
	O.PresenceModificationHandle = Mod;
	EOS_Presence_SetPresence(Presence, &O, nullptr, &RixeEpic::OnPresenceSet);
	EOS_PresenceModification_Release(Mod);

	SentRichText = Rich;
	SentJoinInfo = JoinInfo;
	UE_LOG(LogRixeEpic, Log, TEXT("Epic presence: \"%s\", code shared with friends: %s."), *Rich, JoinInfo.IsEmpty() ? TEXT("no") : TEXT("yes"));
}

void URixeEpicAccountSubsystem::SetShareCodeWithFriends(bool bShare)
{
	bShareCode = bShare;
	RixeEpicPrefs::Set(TEXT("share_code_with_friends"), bShare);
	UpdatePresence();
}

bool URixeEpicAccountSubsystem::FindFriend(const FString& Name, FString& OutAccountId, FString& OutDisplayName, FString& OutNote) const
{
	if (State != ERixeEpicState::SignedIn)
	{
		OutNote = TEXT("Connecte d'abord ton compte Epic : /epic");
		return false;
	}
	TArray<const FRixeEpicFriend*> Matches;
	for (const FRixeEpicFriend& F : Friends)
	{
		if (!F.DisplayName.IsEmpty() && F.DisplayName.StartsWith(Name, ESearchCase::IgnoreCase))
		{
			if (F.DisplayName.Equals(Name, ESearchCase::IgnoreCase))
			{
				Matches = { &F };
				break;
			}
			Matches.Add(&F);
		}
	}
	if (Matches.Num() != 1)
	{
		OutNote = Matches.Num() == 0 ? FString::Printf(TEXT("Aucun ami Epic nomme \"%s\". Tape /amis."), *Name)
			: FString::Printf(TEXT("Plusieurs amis commencent par \"%s\" : precise le nom."), *Name);
		return false;
	}
	OutAccountId = Matches[0]->AccountId;
	OutDisplayName = Matches[0]->DisplayName;
	return true;
}

bool URixeEpicAccountSubsystem::JoinFriend(const FString& Name, FString& OutNote)
{
	FString FriendId, FriendName;
	if (!FindFriend(Name, FriendId, FriendName, OutNote))
	{
		return false;
	}
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HPresence Presence = P ? EOS_Platform_GetPresenceInterface(P) : nullptr;
	char Join[EOS_PRESENCEMODIFICATION_JOININFO_MAX_LENGTH + 1] = {};
	int32_t Len = sizeof(Join);
	EOS_Presence_GetJoinInfoOptions J = {};
	J.ApiVersion = EOS_PRESENCE_GETJOININFO_API_LATEST;
	J.LocalUserId = RixeEpic::AccountId(EpicAccountId);
	J.TargetUserId = RixeEpic::AccountId(FriendId);
	const FString Code = (Presence && EOS_Presence_GetJoinInfo(Presence, &J, Join, &Len) == EOS_EResult::EOS_Success) ? FString(UTF8_TO_TCHAR(Join)) : FString();
	if (!URixePrivateCodeSubsystem::LooksLikeCode(Code))
	{
		OutNote = FString::Printf(TEXT("%s n'heberge pas de partie ouverte a ses amis."), *FriendName);
		return false;
	}
	HandleJoinAccepted(Code);
	OutNote = FString::Printf(TEXT("Connexion a la partie de %s..."), *FriendName);
	return true;
}

void URixeEpicAccountSubsystem::AcknowledgeUiEvent(uint64 UiEventId)
{
	EOS_HPlatform P = static_cast<EOS_HPlatform>(Platform());
	EOS_HUI UI = P ? EOS_Platform_GetUIInterface(P) : nullptr;
	if (UI && UiEventId != EOS_UI_EVENTID_INVALID)
	{
		EOS_UI_AcknowledgeEventIdOptions O = {};
		O.ApiVersion = EOS_UI_ACKNOWLEDGEEVENTID_API_LATEST;
		O.UiEventId = static_cast<EOS_UI_EventId>(UiEventId);
		O.Result = EOS_EResult::EOS_Success;
		EOS_UI_AcknowledgeEventId(UI, &O);
	}
}

void URixeEpicAccountSubsystem::HandleJoinAccepted(const FString& JoinInfo)
{
	UGameInstance* GI = GetGameInstance();
	URixePrivateCodeSubsystem* Codes = GI ? GI->GetSubsystem<URixePrivateCodeSubsystem>() : nullptr;
	// The join info comes from another player: only a well-formed private code is used, through the normal code path.
	if (!Codes || !URixePrivateCodeSubsystem::LooksLikeCode(JoinInfo))
	{
		UE_LOG(LogRixeEpic, Warning, TEXT("Epic join request ignored: no valid private code."));
		return;
	}
	const APlayerController* PC = GI->GetFirstLocalPlayerController();
	Codes->JoinWithCode(JoinInfo, PC && PC->PlayerState ? PC->PlayerState->GetPlayerName() : FString());
}

bool URixeEpicAccountSubsystem::HandleChatCommand(const FString& Msg, FString& OutNote)
{
	TArray<FString> Parts;
	Msg.TrimStartAndEnd().ParseIntoArrayWS(Parts);
	if (Parts.Num() == 0)
	{
		return false;
	}
	const FString Cmd = Parts[0].ToLower();
	const FString Arg = Parts.Num() > 1 ? Parts[1].ToLower() : FString();
	if (Cmd == TEXT("/epic"))
	{
		if (Arg == TEXT("off"))
		{
			SignOut();
			OutNote = TEXT("Compte Epic deconnecte : tu joues sans compte.");
		}
		else if (State == ERixeEpicState::SignedIn)
		{
			OutNote = FString::Printf(TEXT("Connecte avec le compte Epic %s. /epic off pour te deconnecter."), *DisplayName);
		}
		else
		{
			SignIn();
			OutNote = State == ERixeEpicState::SigningIn ? TEXT("Connexion au compte Epic (fenetre Epic)...")
				: TEXT("Compte Epic indisponible : EOS n'est pas actif.");
		}
		return true;
	}
	if (Cmd == TEXT("/amis"))
	{
		if (State != ERixeEpicState::SignedIn)
		{
			OutNote = TEXT("Liste d'amis : connecte ton compte Epic avec /epic (optionnel).");
			return true;
		}
		RefreshFriends();
		TArray<FString> Lines;
		for (const FRixeEpicFriend& F : Friends)
		{
			if (Lines.Num() >= 10)
			{
				break;
			}
			Lines.Add(FString::Printf(TEXT("%s - %s%s"), F.DisplayName.IsEmpty() ? TEXT("?") : *F.DisplayName,
				F.bOnline ? (F.Status.IsEmpty() ? TEXT("en ligne") : *F.Status) : TEXT("hors ligne"),
				F.bJoinable ? TEXT(" (/rejoindre)") : TEXT("")));
		}
		OutNote = Lines.Num() == 0 ? TEXT("Aucun ami Epic pour l'instant.") : FString::Join(Lines, TEXT(" | "));
		return true;
	}
	if (Cmd == TEXT("/rejoindre"))
	{
		if (Parts.Num() < 2)
		{
			OutNote = TEXT("Usage : /rejoindre NOM_DE_L_AMI");
			return true;
		}
		JoinFriend(FString::Join(TArrayView<const FString>(Parts).RightChop(1), TEXT(" ")), OutNote);
		return true;
	}
	if (Cmd == TEXT("/presence"))
	{
		if (Arg == TEXT("on") || Arg == TEXT("off"))
		{
			SetShareCodeWithFriends(Arg == TEXT("on"));
		}
		OutNote = bShareCode ? TEXT("Tes amis Epic peuvent rejoindre ta partie avec code (/presence off pour arreter).")
			: TEXT("Ton code n'est pas partage avec tes amis Epic (/presence on pour le partager).");
		return true;
	}
	return false;
}
