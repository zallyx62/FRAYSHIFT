// RIXE phase 3: anonymous EOS identity (EOS Connect with a device id).
#include "RixeOnlineSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "HAL/IConsoleManager.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "IOnlineSubsystemEOS.h"
#include "IEOSSDKManager.h"

#include "eos_connect.h"
#include "eos_sdk.h"

DEFINE_LOG_CATEGORY_STATIC(LogRixeEOS, Log, All);

static TAutoConsoleVariable<int32> CVarRixeEOSAutoLogin(
	TEXT("rixe.eos.AutoLogin"), 1,
	TEXT("1: log the local player into EOS anonymously when the game instance starts and EOS is the active online subsystem."));

namespace RixeEOS
{
	using FWeakSub = TWeakObjectPtr<URixeOnlineSubsystem>;

	static void EOS_CALL OnCreateDeviceId(const EOS_Connect_CreateDeviceIdCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;	// EOS will call again with the final result and the same ClientData
		}
		FWeakSub* Weak = static_cast<FWeakSub*>(Data->ClientData);
		if (URixeOnlineSubsystem* Sub = Weak->Get())
		{
			Sub->HandleCreateDeviceId(static_cast<int32>(Data->ResultCode));
		}
		delete Weak;
	}

	static void EOS_CALL OnConnectLogin(const EOS_Connect_LoginCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;	// EOS will call again with the final result and the same ClientData
		}
		FWeakSub* Weak = static_cast<FWeakSub*>(Data->ClientData);
		if (URixeOnlineSubsystem* Sub = Weak->Get())
		{
			Sub->HandleConnectLogin(static_cast<int32>(Data->ResultCode), Data->LocalUserId, Data->ContinuanceToken);
		}
		delete Weak;
	}

	static void EOS_CALL OnCreateUser(const EOS_Connect_CreateUserCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;	// EOS will call again with the final result and the same ClientData
		}
		FWeakSub* Weak = static_cast<FWeakSub*>(Data->ClientData);
		if (URixeOnlineSubsystem* Sub = Weak->Get())
		{
			Sub->HandleCreateUser(static_cast<int32>(Data->ResultCode), Data->LocalUserId);
		}
		delete Weak;
	}

	struct FVerifyContext
	{
		FString ExpectedId;
		TFunction<void(bool)> Done;
	};

	static void EOS_CALL OnVerifyIdToken(const EOS_Connect_VerifyIdTokenCallbackInfo* Data)
	{
		if (!EOS_EResult_IsOperationComplete(Data->ResultCode))
		{
			return;
		}
		FVerifyContext* Ctx = static_cast<FVerifyContext*>(Data->ClientData);
		bool bOk = false;
		if (Data->ResultCode == EOS_EResult::EOS_Success && EOS_ProductUserId_IsValid(Data->ProductUserId))
		{
			char Buffer[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
			int32_t Length = sizeof(Buffer);
			bOk = EOS_ProductUserId_ToString(Data->ProductUserId, Buffer, &Length) == EOS_EResult::EOS_Success
				&& Ctx->ExpectedId.Equals(UTF8_TO_TCHAR(Buffer), ESearchCase::IgnoreCase);
		}
		if (Ctx->Done)
		{
			Ctx->Done(bOk);
		}
		delete Ctx;
	}

	static FString ResultString(int32 Code)
	{
		return UTF8_TO_TCHAR(EOS_EResult_ToString(static_cast<EOS_EResult>(Code)));
	}
}

void URixeOnlineSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UGameInstance* GI = GetGameInstance();
	if (GI && !IsRunningDedicatedServer() && CVarRixeEOSAutoLogin.GetValueOnGameThread() != 0)
	{
		bAutoLoginScheduled = true;
		GI->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (State == ERixeEOSLoginState::NotLoggedIn)
			{
				LoginAnonymous(TEXT("Joueur RIXE"));
			}
		}));
	}
}

void URixeOnlineSubsystem::Deinitialize()
{
	// Pending EOS callbacks hold weak pointers only; nothing else to release.
	Super::Deinitialize();
}

void* URixeOnlineSubsystem::GetConnectHandle() const
{
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	IOnlineSubsystem* OSS = World ? Online::GetSubsystem(World, FName(TEXT("EOS"))) : IOnlineSubsystem::Get(FName(TEXT("EOS")));
	if (!OSS)
	{
		return nullptr;
	}
	IOnlineSubsystemEOS* EOSSub = static_cast<IOnlineSubsystemEOS*>(OSS);
	IEOSPlatformHandlePtr Platform = EOSSub->GetEOSPlatformHandle();
	if (!Platform.IsValid())
	{
		return nullptr;
	}
	const EOS_HPlatform PlatformHandle = *Platform;
	return PlatformHandle ? EOS_Platform_GetConnectInterface(PlatformHandle) : nullptr;
}

void URixeOnlineSubsystem::LoginAnonymous(const FString& DisplayName)
{
	if (State == ERixeEOSLoginState::LoggingIn || State == ERixeEOSLoginState::LoggedIn)
	{
		return;
	}

	EOS_HConnect Connect = static_cast<EOS_HConnect>(GetConnectHandle());
	if (!Connect)
	{
		State = ERixeEOSLoginState::Unavailable;
		LastError = TEXT("EOS unavailable: the game runs in LAN/direct mode");
		UE_LOG(LogRixeEOS, Log, TEXT("Anonymous login skipped: EOS is not the active online subsystem."));
		OnLoginComplete.Broadcast(false, LastError);
		return;
	}

	State = ERixeEOSLoginState::LoggingIn;
	PendingDisplayName = DisplayName.IsEmpty() ? TEXT("Joueur RIXE") : DisplayName.Left(32);
	UE_LOG(LogRixeEOS, Log, TEXT("Anonymous login: creating/reusing the device id."));

	EOS_Connect_CreateDeviceIdOptions Options = {};
	Options.ApiVersion = EOS_CONNECT_CREATEDEVICEID_API_LATEST;
	Options.DeviceModel = "PC Windows";
	EOS_Connect_CreateDeviceId(Connect, &Options, new RixeEOS::FWeakSub(this), &RixeEOS::OnCreateDeviceId);
}

void URixeOnlineSubsystem::HandleCreateDeviceId(int32 ResultCode)
{
	const EOS_EResult Result = static_cast<EOS_EResult>(ResultCode);
	// DuplicateNotAllowed means this machine/user already has a device id: reuse it.
	if (Result != EOS_EResult::EOS_Success && Result != EOS_EResult::EOS_DuplicateNotAllowed)
	{
		Finish(false, FString::Printf(TEXT("EOS device id failed (%s)"), *RixeEOS::ResultString(ResultCode)));
		return;
	}
	ConnectLogin();
}

void URixeOnlineSubsystem::ConnectLogin()
{
	EOS_HConnect Connect = static_cast<EOS_HConnect>(GetConnectHandle());
	if (!Connect)
	{
		Finish(false, TEXT("EOS unavailable during login"));
		return;
	}

	const FTCHARToUTF8 NameUtf8(*PendingDisplayName);

	EOS_Connect_Credentials Credentials = {};
	Credentials.ApiVersion = EOS_CONNECT_CREDENTIALS_API_LATEST;
	Credentials.Token = nullptr;	// must be null for device id credentials
	Credentials.Type = EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN;

	EOS_Connect_UserLoginInfo LoginInfo = {};
	LoginInfo.ApiVersion = EOS_CONNECT_USERLOGININFO_API_LATEST;
	LoginInfo.DisplayName = NameUtf8.Get();
	LoginInfo.NsaIdToken = nullptr;

	EOS_Connect_LoginOptions Options = {};
	Options.ApiVersion = EOS_CONNECT_LOGIN_API_LATEST;
	Options.Credentials = &Credentials;
	Options.UserLoginInfo = &LoginInfo;

	EOS_Connect_Login(Connect, &Options, new RixeEOS::FWeakSub(this), &RixeEOS::OnConnectLogin);
}

void URixeOnlineSubsystem::HandleConnectLogin(int32 ResultCode, void* LocalUserId, void* ContinuanceToken)
{
	const EOS_EResult Result = static_cast<EOS_EResult>(ResultCode);
	if (Result == EOS_EResult::EOS_Success)
	{
		HandleCreateUser(ResultCode, LocalUserId);
		return;
	}
	if (Result == EOS_EResult::EOS_InvalidUser && ContinuanceToken)
	{
		// First login with this device id: create the EOS product user.
		EOS_HConnect Connect = static_cast<EOS_HConnect>(GetConnectHandle());
		if (!Connect)
		{
			Finish(false, TEXT("EOS unavailable during account creation"));
			return;
		}
		UE_LOG(LogRixeEOS, Log, TEXT("Anonymous login: first use, creating the EOS product user."));
		EOS_Connect_CreateUserOptions Options = {};
		Options.ApiVersion = EOS_CONNECT_CREATEUSER_API_LATEST;
		Options.ContinuanceToken = static_cast<EOS_ContinuanceToken>(ContinuanceToken);
		EOS_Connect_CreateUser(Connect, &Options, new RixeEOS::FWeakSub(this), &RixeEOS::OnCreateUser);
		return;
	}
	Finish(false, FString::Printf(TEXT("EOS login failed (%s)"), *RixeEOS::ResultString(ResultCode)));
}

void URixeOnlineSubsystem::HandleCreateUser(int32 ResultCode, void* LocalUserId)
{
	const EOS_EResult Result = static_cast<EOS_EResult>(ResultCode);
	EOS_ProductUserId UserId = static_cast<EOS_ProductUserId>(LocalUserId);
	if (Result != EOS_EResult::EOS_Success || !EOS_ProductUserId_IsValid(UserId))
	{
		Finish(false, FString::Printf(TEXT("EOS account creation failed (%s)"), *RixeEOS::ResultString(ResultCode)));
		return;
	}
	char Buffer[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
	int32_t Length = sizeof(Buffer);
	if (EOS_ProductUserId_ToString(UserId, Buffer, &Length) == EOS_EResult::EOS_Success)
	{
		ProductUserId = UTF8_TO_TCHAR(Buffer);
	}
	Finish(true, TEXT("EOS login OK"));
}

void URixeOnlineSubsystem::Finish(bool bSuccess, const FString& Message)
{
	State = bSuccess ? ERixeEOSLoginState::LoggedIn : ERixeEOSLoginState::Failed;
	LastError = bSuccess ? FString() : Message;
	if (bSuccess)
	{
		UE_LOG(LogRixeEOS, Log, TEXT("Anonymous login OK, product user %s."), *Redact(ProductUserId));
	}
	else
	{
		UE_LOG(LogRixeEOS, Warning, TEXT("Anonymous login failed: %s"), *Message);
	}
	OnLoginComplete.Broadcast(bSuccess, Message);
}

FString URixeOnlineSubsystem::Redact(const FString& Id)
{
	return Id.Len() > 6 ? Id.Left(3) + TEXT("...") + Id.Right(3) : TEXT("...");
}

FString URixeOnlineSubsystem::CopyIdToken() const
{
	EOS_HConnect Connect = static_cast<EOS_HConnect>(GetConnectHandle());
	if (!Connect || !IsLoggedIn())
	{
		return FString();
	}
	const FTCHARToUTF8 IdUtf8(*ProductUserId);
	EOS_Connect_CopyIdTokenOptions Options = {};
	Options.ApiVersion = EOS_CONNECT_COPYIDTOKEN_API_LATEST;
	Options.LocalUserId = EOS_ProductUserId_FromString(IdUtf8.Get());
	EOS_Connect_IdToken* Token = nullptr;
	FString Jwt;
	if (EOS_Connect_CopyIdToken(Connect, &Options, &Token) == EOS_EResult::EOS_Success && Token)
	{
		Jwt = UTF8_TO_TCHAR(Token->JsonWebToken);
		EOS_Connect_IdToken_Release(Token);
	}
	return Jwt;
}

bool URixeOnlineSubsystem::VerifyIdToken(const FString& ExpectedId, const FString& Jwt, TFunction<void(bool)> Done) const
{
	EOS_HConnect Connect = static_cast<EOS_HConnect>(GetConnectHandle());
	if (!Connect || ExpectedId.IsEmpty() || Jwt.IsEmpty())
	{
		return false;
	}
	const FTCHARToUTF8 IdUtf8(*ExpectedId);
	const FTCHARToUTF8 JwtUtf8(*Jwt);
	EOS_Connect_IdToken Token = {};
	Token.ApiVersion = EOS_CONNECT_IDTOKEN_API_LATEST;
	Token.ProductUserId = EOS_ProductUserId_FromString(IdUtf8.Get());
	Token.JsonWebToken = JwtUtf8.Get();
	if (!EOS_ProductUserId_IsValid(Token.ProductUserId))
	{
		return false;
	}
	EOS_Connect_VerifyIdTokenOptions Options = {};
	Options.ApiVersion = EOS_CONNECT_VERIFYIDTOKEN_API_LATEST;
	Options.IdToken = &Token;
	EOS_Connect_VerifyIdToken(Connect, &Options, new RixeEOS::FVerifyContext{ExpectedId, MoveTemp(Done)}, &RixeEOS::OnVerifyIdToken);
	return true;
}
