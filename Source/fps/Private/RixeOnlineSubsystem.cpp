// RIXE phase 3: anonymous EOS identity (EOS Connect with a device id).
#include "RixeOnlineSubsystem.h"
#include "RixeEpicAccountSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "HAL/IConsoleManager.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "IOnlineSubsystemEOS.h"
#include "IEOSSDKManager.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/PendingNetGame.h"
#include "HAL/PlatformTime.h"
#include "Modules/ModuleManager.h"
#include "SocketSubsystem.h"
#include "SocketSubsystemModule.h"
#include "SocketSubsystemEOS.h"
#include "SocketSubsystemEOSUtils.h"

#include "eos_connect.h"
#include "eos_p2p.h"
#include "eos_sdk.h"

DEFINE_LOG_CATEGORY_STATIC(LogRixeEOS, Log, All);

static TAutoConsoleVariable<int32> CVarRixeEOSAutoLogin(
	TEXT("rixe.eos.AutoLogin"), 1,
	TEXT("1: log the local player into EOS anonymously when the game instance starts and EOS is the active online subsystem."));

static TAutoConsoleVariable<int32> CVarRixeEOSP2P(
	TEXT("rixe.net.EOSP2P"), 0,
	TEXT("1: after the anonymous EOS login, route the game net driver through EOS P2P (NAT traversal, Epic relays as ")
	TEXT("fallback) so a private-code match is reachable without port forwarding. A P2P listen server does not accept ")
	TEXT("direct IP joins. 0 (default): direct IP/LAN only. Read when the login completes; restart the game to change it."));

/**
 * EOS P2P transport (phase 3 item 2). The engine's NetDriverEOS gets its local EOS user from the socket subsystem
 * that OnlineSubsystemEOS creates, and that one only knows users logged in through OnlineSubsystemEOS. RIXE logs in
 * through its own EOS Connect device-id login (see section 34 of SUIVI_PHASES_RIXE.md), so it installs an
 * FSocketSubsystemEOS of its own whose utils return the RIXE product user id, and points GameNetDriver at
 * NetDriverEOS. NetDriverEOS falls back to the IP net driver for every non-"EOS:" address, so direct joins still work.
 */
namespace RixeP2P
{
	static const TCHAR* EOSDriverClass = TEXT("/Script/SocketSubsystemEOS.NetDriverEOS");
	static const TCHAR* IpDriverClass = TEXT("/Script/OnlineSubsystemUtils.IpNetDriver");
	static const TCHAR* EOSSocketApi = TEXT("p2pSocketsEOS");	// FSocketSubsystemEOS::GetSocketAPIName()

	/** Game instances with P2P active, and the GameNetDriver definition to restore when the last one stops. */
	static int32 ActiveUsers = 0;
	static FName SavedDriverClass;
	static FName SavedDriverFallback;
	/** Socket subsystems installed by RIXE (to tell them apart from the engine's). */
	static TSet<FSocketSubsystemEOS*> Installed;

	class FUtils : public ISocketSubsystemEOSUtils
	{
	public:
		FUtils(URixeOnlineSubsystem* InOwner, FName InInstance) : Owner(InOwner), Instance(InInstance) {}

		virtual EOS_ProductUserId GetLocalUserId() override
		{
			const URixeOnlineSubsystem* Sub = Owner.Get();
			if (!Sub || !Sub->IsLoggedIn())
			{
				return nullptr;
			}
			const FTCHARToUTF8 Id(*Sub->GetProductUserId());
			return EOS_ProductUserId_FromString(Id.Get());
		}
		virtual FString GetSessionId() override { return FString(); }
		virtual FName GetSubsystemInstanceName() override { return Instance; }
		virtual bool IsLoggedIn() override
		{
			const URixeOnlineSubsystem* Sub = Owner.Get();
			return Sub && Sub->IsLoggedIn();
		}
		bool IsOwnedBy(const URixeOnlineSubsystem* Sub) const { return Owner.Get() == Sub; }

	private:
		TWeakObjectPtr<URixeOnlineSubsystem> Owner;
		FName Instance;
	};

	static FNetDriverDefinition* FindGameDriverDefinition()
	{
		if (!GEngine)
		{
			return nullptr;
		}
		for (FNetDriverDefinition& Def : GEngine->NetDriverDefinitions)
		{
			if (Def.DefName == NAME_GameNetDriver)
			{
				return &Def;
			}
		}
		return nullptr;
	}

	/** Shuts a socket subsystem down (unregisters it and drops it from the engine's per-world lists). */
	static void Release(FSocketSubsystemEOS* Sockets, bool bDelete)
	{
		Sockets->Shutdown();
		if (bDelete && Installed.Remove(Sockets) > 0)
		{
			delete Sockets;
		}
	}
}

namespace RixePeer
{
	using FWeak = TWeakObjectPtr<URixeOnlineSubsystem>;

	static void Notify(void* ClientData, EOS_ProductUserId Remote, bool bClosed)
	{
		URixeOnlineSubsystem* Self = ClientData ? static_cast<FWeak*>(ClientData)->Get() : nullptr;
		char Buffer[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
		int32_t Len = sizeof(Buffer);
		if (Self && EOS_ProductUserId_ToString(Remote, Buffer, &Len) == EOS_EResult::EOS_Success)
		{
			Self->OnPeerLinkEvent(UTF8_TO_TCHAR(Buffer), bClosed);
		}
	}

	static void EOS_CALL OnEstablished(const EOS_P2P_OnPeerConnectionEstablishedInfo* Data)
	{
		if (!Data || Data->ConnectionType != EOS_EConnectionEstablishedType::EOS_CET_Reconnection)
		{
			return;
		}
		Notify(Data->ClientData, Data->RemoteUserId, false);
	}

	static void EOS_CALL OnClosed(const EOS_P2P_OnRemoteConnectionClosedInfo* Data)
	{
		if (!Data || Data->Reason == EOS_EConnectionClosedReason::EOS_CCR_ClosedByLocalUser)
		{
			return;	// our own close (match change, shutdown): the game connection is going away already
		}
		Notify(Data->ClientData, Data->RemoteUserId, true);
	}
}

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
			if (State != ERixeEOSLoginState::NotLoggedIn)
			{
				return;
			}
			URixeEpicAccountSubsystem* Epic = GetGameInstance() ? GetGameInstance()->GetSubsystem<URixeEpicAccountSubsystem>() : nullptr;
			const bool bEpicChosen = URixeEpicAccountSubsystem::IsPreferred();
			UE_LOG(LogRixeEOS, Log, TEXT("Start-up identity: %s."), bEpicChosen ? (Epic ? TEXT("Epic account chosen, signing in silently") : TEXT("Epic account chosen but unavailable, anonymous")) : TEXT("anonymous (no Epic account chosen)"));
			if (!Epic || !bEpicChosen)
			{
				LoginAnonymous(TEXT("Joueur RIXE"));
				return;
			}
			// The player chose the optional Epic account earlier: silent sign-in first, anonymous on any failure
			// or if EOS has not answered within 20 s.
			State = ERixeEOSLoginState::LoggingIn;
			bWaitingForEpic = true;
			FTimerHandle Fallback;
			GetGameInstance()->GetTimerManager().SetTimer(Fallback, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (bWaitingForEpic && State == ERixeEOSLoginState::LoggingIn)
				{
					bWaitingForEpic = false;
					State = ERixeEOSLoginState::NotLoggedIn;
					UE_LOG(LogRixeEOS, Log, TEXT("Epic account sign-in took too long at start-up: anonymous identity."));
					LoginAnonymous(TEXT("Joueur RIXE"));
				}
			}), 20.0f, false);
			Epic->SilentSignIn([WeakThis = TWeakObjectPtr<URixeOnlineSubsystem>(this)](bool bOk, const FString& Jwt)
			{
				URixeOnlineSubsystem* Self = WeakThis.Get();
				if (!Self || !Self->bWaitingForEpic || Self->State != ERixeEOSLoginState::LoggingIn)
				{
					return;	// the time-out already fell back to the anonymous identity
				}
				Self->bWaitingForEpic = false;
				Self->State = ERixeEOSLoginState::NotLoggedIn;
				if (bOk && !Jwt.IsEmpty())
				{
					Self->LoginWithEpicIdToken(Jwt);
				}
				else
				{
					UE_LOG(LogRixeEOS, Log, TEXT("Epic account not available at start-up: anonymous identity."));
					Self->LoginAnonymous(TEXT("Joueur RIXE"));
				}
			});
		}));
	}
}

void URixeOnlineSubsystem::Deinitialize()
{
	// Pending EOS callbacks hold weak pointers only.
	DisableP2P();
	Super::Deinitialize();
}

void URixeOnlineSubsystem::EnableP2P()
{
	if (bP2PActive)
	{
		return;
	}
	if (CVarRixeEOSP2P.GetValueOnGameThread() == 0)
	{
		UE_LOG(LogRixeEOS, Log, TEXT("EOS P2P transport off (rixe.net.EOSP2P=0): private codes publish the direct address."));
		return;
	}
	if (IsRunningDedicatedServer() || !IsLoggedIn())
	{
		return;
	}
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	IOnlineSubsystem* OSS = World ? Online::GetSubsystem(World, FName(TEXT("EOS"))) : nullptr;
	IEOSPlatformHandlePtr Platform = OSS ? static_cast<IOnlineSubsystemEOS*>(OSS)->GetEOSPlatformHandle() : nullptr;
	FNetDriverDefinition* Def = RixeP2P::FindGameDriverDefinition();
	if (!Platform.IsValid() || !Def)
	{
		UE_LOG(LogRixeEOS, Warning, TEXT("EOS P2P transport not enabled: EOS platform or GameNetDriver definition missing."));
		return;
	}
	const FName Instance = OSS->GetInstanceName();

	// The engine registers one EOS socket subsystem by name; NetDriverEOS looks it up per world. Replace the one
	// created by OnlineSubsystemEOS for this world (it has no logged-in user) with one bound to the RIXE login.
	ISocketSubsystem* Current = ISocketSubsystem::Get(EOS_SOCKETSUBSYSTEM);
	if (Current && FCString::Strcmp(Current->GetSocketAPIName(), RixeP2P::EOSSocketApi) == 0)
	{
		FSocketSubsystemEOS* CurrentEOS = static_cast<FSocketSubsystemEOS*>(Current);
		ISocketSubsystemEOSUtilsPtr Utils = CurrentEOS->GetSocketSubsystemEOSUtils();
		const bool bOurs = RixeP2P::Installed.Contains(CurrentEOS);
		const bool bStale = bOurs && (!Utils.IsValid() || !Utils->IsLoggedIn());
		if (bStale || (!bOurs && Utils.IsValid() && Utils->GetSubsystemInstanceName() == Instance))
		{
			RixeP2P::Release(CurrentEOS, bOurs);
		}
		else
		{
			// Another game instance (multi-client PIE on one PC) owns it: keep the direct path for this one.
			UE_LOG(LogRixeEOS, Warning, TEXT("EOS P2P transport not enabled: the EOS socket subsystem belongs to another game instance."));
			return;
		}
	}
	FSocketSubsystemEOS* Sockets = new FSocketSubsystemEOS(Platform, MakeShared<RixeP2P::FUtils, ESPMode::ThreadSafe>(this, Instance));
	RixeP2P::Installed.Add(Sockets);
	FString Error;
	if (!Sockets->Init(Error) || ISocketSubsystem::Get(EOS_SOCKETSUBSYSTEM) != Sockets)
	{
		UE_LOG(LogRixeEOS, Warning, TEXT("EOS P2P transport not enabled: socket subsystem init failed (%s)."), *Error);
		RixeP2P::Release(Sockets, true);
		return;
	}
	P2PSockets = Sockets;

	if (RixeP2P::ActiveUsers++ == 0)
	{
		RixeP2P::SavedDriverClass = Def->DriverClassName;
		RixeP2P::SavedDriverFallback = Def->DriverClassNameFallback;
		Def->DriverClassName = FName(RixeP2P::EOSDriverClass);
		Def->DriverClassNameFallback = FName(RixeP2P::IpDriverClass);
	}
	bP2PActive = true;
	if (GEngine && !NetFailureHandle.IsValid())
	{
		NetFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &URixeOnlineSubsystem::HandleNetworkFailure);
	}
	RegisterPeerNotify();
	FString Relay;
	GConfig->GetString(TEXT("SocketSubsystemEOS"), TEXT("RelayControl"), Relay, GEngineIni);
	UE_LOG(LogRixeEOS, Log, TEXT("EOS P2P transport on: the next listen server is reachable through EOS P2P (relay control: %s)."),
		Relay.IsEmpty() ? TEXT("SDK default, AllowRelays") : *Relay);
}

void URixeOnlineSubsystem::DisableP2P()
{
	if (!bP2PActive)
	{
		return;
	}
	bP2PActive = false;
	if (GEngine && NetFailureHandle.IsValid())
	{
		GEngine->OnNetworkFailure().Remove(NetFailureHandle);
		NetFailureHandle.Reset();
	}
	if (UGameInstance* GI = GetGameInstance())
	{
		GI->GetTimerManager().ClearTimer(ReconnectHandle);
	}
	UnregisterPeerNotify();
	if (--RixeP2P::ActiveUsers == 0)
	{
		if (FNetDriverDefinition* Def = RixeP2P::FindGameDriverDefinition())
		{
			Def->DriverClassName = RixeP2P::SavedDriverClass;
			Def->DriverClassNameFallback = RixeP2P::SavedDriverFallback;
		}
	}
	// PIE shuts the game instance down before the world's net driver, which still uses these sockets:
	// release the socket subsystem on the next frame. At exit the ticker never runs and the process frees it.
	FSocketSubsystemEOS* Sockets = static_cast<FSocketSubsystemEOS*>(P2PSockets);
	P2PSockets = nullptr;
	if (Sockets)
	{
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Sockets](float)
		{
			if (RixeP2P::Installed.Contains(Sockets))
			{
				RixeP2P::Release(Sockets, true);
			}
			return false;
		}));
	}
	UE_LOG(LogRixeEOS, Log, TEXT("EOS P2P transport off for this game instance; GameNetDriver restored when unused."));
}

void URixeOnlineSubsystem::HandleNetworkFailure(UWorld* /*World*/, UNetDriver* NetDriver, ENetworkFailure::Type Type, const FString& /*Error*/)
{
	UGameInstance* GI = GetGameInstance();
	if (!bP2PActive || !GI || !GEngine || !NetDriver || NetDriver->NetDriverName != NAME_PendingNetDriver)
	{
		return;	// only a failed connection attempt, never a drop during play
	}
	// The pending driver has no world yet: find this game instance's context that owns it.
	const FWorldContext* Ctx = nullptr;
	for (const FWorldContext& Each : GEngine->GetWorldContexts())
	{
		if (Each.OwningGameInstance == GI && Each.PendingNetGame && Each.PendingNetGame->GetNetDriver() == NetDriver)
		{
			Ctx = &Each;
			break;
		}
	}
	if (!Ctx)
	{
		return;
	}
	const FURL Target = Ctx->PendingNetGame->URL;
	if (!Target.Host.StartsWith(TEXT("EOS:"), ESearchCase::IgnoreCase))
	{
		return;	// direct IP path unchanged
	}
	const double Now = FPlatformTime::Seconds();
	// LastURL is the last map loaded: the host itself after a successful connection, the offline map after a failure.
	const bool bSameHostAsBefore = Ctx->LastURL.Host.Equals(Target.Host, ESearchCase::IgnoreCase);
	if (bSameHostAsBefore || !ReconnectHost.Equals(Target.Host, ESearchCase::IgnoreCase) || Now - ReconnectSince > 120.0)
	{
		ReconnectHost = Target.Host;	// a new sequence: we were connected to this host, or another host, or long ago
		ReconnectTries = 0;
	}
	ReconnectSince = Now;
	// A first join is retried only when the host side closed the EOS link while connecting (ConnectionLost, e.g.
	// the host was changing match or cleaning up this player's stale connection); refusals and time-outs are not.
	if (!bSameHostAsBefore && ReconnectTries == 0 && Type != ENetworkFailure::ConnectionLost)
	{
		return;
	}
	if (ReconnectTries >= 3)
	{
		UE_LOG(LogRixeEOS, Log, TEXT("EOS P2P: connection to the host failed after 3 retries; giving up."));
		return;	// stays at 3 until a successful connection, another host or 2 min without failure
	}
	++ReconnectTries;
	UE_LOG(LogRixeEOS, Log, TEXT("EOS P2P: connection to the host failed while connecting (%s); retry %d/3 in 3 s."),
		ENetworkFailure::ToString(Type), ReconnectTries);
	// FURL::ToString writes "EOS:<id>/Map?..." and FURL would parse "EOS:" back as a protocol (invalid URL):
	// bracket the host, as the private-code join does ("[EOS:<id>]").
	FString Url = Target.ToString();
	if (Url.StartsWith(Target.Host))
	{
		Url = TEXT("[") + Target.Host + TEXT("]") + Url.Mid(Target.Host.Len());
	}
	GI->GetTimerManager().SetTimer(ReconnectHandle, FTimerDelegate::CreateWeakLambda(this, [this, Url]()
	{
		UGameInstance* G = GetGameInstance();
		UWorld* W = G ? G->GetWorld() : nullptr;
		if (bP2PActive && W && W->GetNetMode() == NM_Standalone)
		{
			GEngine->SetClientTravel(W, *Url, TRAVEL_Absolute);
		}
	}), 3.0f, false);
}

void* URixeOnlineSubsystem::GetPlatformHandle() const
{
	UGameInstance* GI = GetGameInstance();
	UWorld* World = GI ? GI->GetWorld() : nullptr;
	IOnlineSubsystem* OSS = World ? Online::GetSubsystem(World, FName(TEXT("EOS"))) : IOnlineSubsystem::Get(FName(TEXT("EOS")));
	IEOSPlatformHandlePtr Platform = OSS ? static_cast<IOnlineSubsystemEOS*>(OSS)->GetEOSPlatformHandle() : nullptr;
	return Platform.IsValid() ? static_cast<void*>(static_cast<EOS_HPlatform>(*Platform)) : nullptr;
}

void URixeOnlineSubsystem::RegisterPeerNotify()
{
	const EOS_HPlatform Platform = static_cast<EOS_HPlatform>(GetPlatformHandle());
	EOS_HP2P P2P = Platform ? EOS_Platform_GetP2PInterface(Platform) : nullptr;
	if (!P2P || PeerNotifyId != 0 || ProductUserId.IsEmpty())
	{
		return;
	}
	const FTCHARToUTF8 IdUtf8(*ProductUserId);
	EOS_P2P_AddNotifyPeerConnectionEstablishedOptions Opt = {};
	Opt.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONESTABLISHED_API_LATEST;
	Opt.LocalUserId = EOS_ProductUserId_FromString(IdUtf8.Get());
	Opt.SocketId = nullptr;	// every socket: the game connection is looked up by the peer's id
	PeerNotifyCtx = new RixePeer::FWeak(this);
	PeerNotifyId = (uint64)EOS_P2P_AddNotifyPeerConnectionEstablished(P2P, &Opt, PeerNotifyCtx, &RixePeer::OnEstablished);
	EOS_P2P_AddNotifyPeerConnectionClosedOptions ClosedOpt = {};
	ClosedOpt.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONCLOSED_API_LATEST;
	ClosedOpt.LocalUserId = Opt.LocalUserId;
	ClosedOpt.SocketId = nullptr;
	PeerClosedNotifyId = (uint64)EOS_P2P_AddNotifyPeerConnectionClosed(P2P, &ClosedOpt, PeerNotifyCtx, &RixePeer::OnClosed);
	if (PeerNotifyId == (uint64)EOS_INVALID_NOTIFICATIONID && PeerClosedNotifyId == (uint64)EOS_INVALID_NOTIFICATIONID)
	{
		PeerNotifyId = PeerClosedNotifyId = 0;
		delete static_cast<RixePeer::FWeak*>(PeerNotifyCtx);
		PeerNotifyCtx = nullptr;
	}
}

void URixeOnlineSubsystem::UnregisterPeerNotify()
{
	if (PeerNotifyId != 0 || PeerClosedNotifyId != 0)
	{
		const EOS_HPlatform Platform = static_cast<EOS_HPlatform>(GetPlatformHandle());
		if (EOS_HP2P P2P = Platform ? EOS_Platform_GetP2PInterface(Platform) : nullptr)
		{
			if (PeerNotifyId != 0 && PeerNotifyId != (uint64)EOS_INVALID_NOTIFICATIONID)
			{
				EOS_P2P_RemoveNotifyPeerConnectionEstablished(P2P, (EOS_NotificationId)PeerNotifyId);
			}
			if (PeerClosedNotifyId != 0 && PeerClosedNotifyId != (uint64)EOS_INVALID_NOTIFICATIONID)
			{
				EOS_P2P_RemoveNotifyPeerConnectionClosed(P2P, (EOS_NotificationId)PeerClosedNotifyId);
			}
		}
		PeerNotifyId = PeerClosedNotifyId = 0;
	}
	delete static_cast<RixePeer::FWeak*>(PeerNotifyCtx);
	PeerNotifyCtx = nullptr;
}

void URixeOnlineSubsystem::OnPeerLinkEvent(const FString& RemoteProductUserId, bool bLinkClosed)
{
	UGameInstance* GI = GetGameInstance();
	if (!GI || RemoteProductUserId.IsEmpty())
	{
		return;
	}
	// Link closed: the game connection can never send again; silent for 2 s already means no live game traffic.
	// Reconnected: EOS also reports a direct/relay switch, e.g. right after connecting while the client loads the
	// map and sends nothing; a crashed player's connection was already silent 15 s before the event: require that,
	// and that it is still silent 8 s after it.
	const double Now = FPlatformTime::Seconds();
	const double SilentSince = bLinkClosed ? Now - 2.0 : Now - 15.0;
	FTimerHandle Handle;
	GI->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, RemoteProductUserId, SilentSince, bLinkClosed]()
	{
		UGameInstance* G = GetGameInstance();
		UWorld* W = G ? G->GetWorld() : nullptr;
		UNetDriver* Driver = W ? W->GetNetDriver() : nullptr;
		if (!Driver || !Driver->IsServer())
		{
			return;
		}
		TArray<UNetConnection*> Stale;
		for (UNetConnection* Conn : Driver->ClientConnections)
		{
			if (Conn && Conn->GetConnectionState() == USOCK_Open && Conn->LastReceiveRealtime < SilentSince
				&& Conn->LowLevelGetRemoteAddress().Contains(RemoteProductUserId, ESearchCase::IgnoreCase))
			{
				Stale.Add(Conn);
			}
		}
		for (UNetConnection* Conn : Stale)
		{
			UE_LOG(LogRixeEOS, Log, TEXT("EOS P2P: player %s: %s; closing their silent game connection."), *Redact(RemoteProductUserId),
				bLinkClosed ? TEXT("EOS closed the P2P link") : TEXT("EOS reconnected the peer but the game connection stays silent (new game session)"));
			Conn->Close();
		}
	}), bLinkClosed ? 0.1f : 8.0f, false);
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

void URixeOnlineSubsystem::LoginWithEpicIdToken(const FString& Jwt)
{
	if (State == ERixeEOSLoginState::LoggingIn || State == ERixeEOSLoginState::LoggedIn || Jwt.IsEmpty())
	{
		return;
	}
	State = ERixeEOSLoginState::LoggingIn;
	PendingEpicToken = Jwt;
	PendingDisplayName = TEXT("Joueur RIXE");
	UE_LOG(LogRixeEOS, Log, TEXT("EOS login with the Epic account."));
	ConnectLogin();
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
	const FTCHARToUTF8 EpicUtf8(*PendingEpicToken);
	const bool bEpic = !PendingEpicToken.IsEmpty();

	EOS_Connect_Credentials Credentials = {};
	Credentials.ApiVersion = EOS_CONNECT_CREDENTIALS_API_LATEST;
	Credentials.Token = bEpic ? EpicUtf8.Get() : nullptr;	// must be null for device id credentials
	Credentials.Type = bEpic ? EOS_EExternalCredentialType::EOS_ECT_EPIC_ID_TOKEN : EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN;

	EOS_Connect_UserLoginInfo LoginInfo = {};
	LoginInfo.ApiVersion = EOS_CONNECT_USERLOGININFO_API_LATEST;
	LoginInfo.DisplayName = NameUtf8.Get();
	LoginInfo.NsaIdToken = nullptr;

	EOS_Connect_LoginOptions Options = {};
	Options.ApiVersion = EOS_CONNECT_LOGIN_API_LATEST;
	Options.Credentials = &Credentials;
	Options.UserLoginInfo = bEpic ? nullptr : &LoginInfo;	// display name: device id only

	bLoggedInWithEpic = bEpic;
	PendingEpicToken.Reset();	// the token is not kept once sent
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
		UE_LOG(LogRixeEOS, Log, TEXT("%s login: first use, creating the EOS product user."), bLoggedInWithEpic ? TEXT("Epic account") : TEXT("Anonymous"));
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
		// The "Anonymous login OK" line is kept for both identities: test tools wait for it.
		UE_LOG(LogRixeEOS, Log, TEXT("Anonymous login OK, product user %s%s."), *Redact(ProductUserId),
			bLoggedInWithEpic ? TEXT(" (Epic account)") : TEXT(""));
		EnableP2P();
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
