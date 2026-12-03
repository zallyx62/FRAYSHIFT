// RIXE phase 3: anonymous EOS identity (EOS Connect with a device id), owner decision 1 Dec 2026.
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RixeOnlineSubsystem.generated.h"

class UNetDriver;

UENUM(BlueprintType)
enum class ERixeEOSLoginState : uint8
{
	NotLoggedIn,
	LoggingIn,
	LoggedIn,
	Failed,
	Unavailable	// EOS is not the active online subsystem (LAN/direct mode)
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRixeEOSLoginComplete, bool, bSuccess, const FString&, Message);

/**
 * Logs the local player into EOS Game Services without an Epic account:
 * EOS_Connect_CreateDeviceId (once per OS user and machine), EOS_Connect_Login with
 * EOS_ECT_DEVICEID_ACCESS_TOKEN, and EOS_Connect_CreateUser on first use.
 *
 * It reuses the EOS platform created by OnlineSubsystemEOS, so it only works when
 * DefaultPlatformService=EOS (local Config/UserEngine.ini). Without EOS the state is
 * Unavailable and the game keeps its LAN/direct path. No credential is logged; the
 * product user id is logged in redacted form only.
 */
UCLASS()
class URixeOnlineSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Starts the anonymous login. DisplayName is informational only (max 32 UTF-8 bytes). */
	UFUNCTION(BlueprintCallable, Category = "RIXE|EOS")
	void LoginAnonymous(const FString& DisplayName);

	/**
	 * Start-up with the optional Epic account (DECISIONS_ONLINE_MODES_2026-12-03): EOS Connect login with an Epic
	 * ID token instead of the device id. The product user is the one linked to the Epic account (created on first use).
	 */
	void LoginWithEpicIdToken(const FString& Jwt);

	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	ERixeEOSLoginState GetLoginState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	bool IsLoggedIn() const { return State == ERixeEOSLoginState::LoggedIn; }

	/** Full EOS product user id (empty until logged in). Not secret, but do not display it publicly. */
	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	FString GetProductUserId() const { return ProductUserId; }

	/** Last error, readable by players (French UI text is built in Blueprints). */
	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	FString GetLastError() const { return LastError; }

	UPROPERTY(BlueprintAssignable, Category = "RIXE|EOS")
	FRixeEOSLoginComplete OnLoginComplete;

	/**
	 * True when this game instance routes the game net driver through EOS P2P (rixe.net.EOSP2P=1 and login OK):
	 * the next listen server is reachable as "[EOS:<product user id>]" through EOS NAT traversal, with Epic relays
	 * as fallback. Direct IP joins keep working as a client; a P2P listen server does not accept direct IP joins.
	 */
	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	bool IsP2PActive() const { return bP2PActive; }

	/** EOS Connect ID token (JWT) of the local user, empty when not logged in. Sent to the host to prove the product user id. */
	FString CopyIdToken() const;

	/**
	 * Host side: asks EOS to verify that Jwt is a valid ID token for ExpectedId. Done(true) runs on the game thread
	 * once EOS confirms. Returns false (Done never called) when EOS is unavailable or the input is malformed.
	 */
	bool VerifyIdToken(const FString& ExpectedId, const FString& Jwt, TFunction<void(bool)> Done) const;

	/** Internal: EOS callbacks (static C trampolines) forward here. */
	void HandleCreateDeviceId(int32 ResultCode);
	void HandleConnectLogin(int32 ResultCode, void* LocalUserId, void* ContinuanceToken);
	void HandleCreateUser(int32 ResultCode, void* LocalUserId);

	/**
	 * Internal (EOS callbacks), host side. A player whose game process ends and who rejoins at once has the same EOS
	 * product user id, so the same net address, and the old game connection swallows the new handshake until the
	 * 60 s time-out. Two EOS signals end that stale connection:
	 * - the P2P link to the peer was closed by EOS (time-out, peer, failure): the game connection can never send
	 *   again; it is closed if it was already silent for 2 s;
	 * - EOS reconnected the peer (EOS_CET_Reconnection): a live client (short outage, direct/relay switch) keeps
	 *   sending; a game connection silent since 15 s before that event and still silent 8 s after it belongs to a
	 *   game process that a new one replaced: closed.
	 * The engine time-out itself is unchanged.
	 */
	void OnPeerLinkEvent(const FString& RemoteProductUserId, bool bLinkClosed);

private:
	void* GetConnectHandle() const;
	/** EOS_HPlatform of the active EOS online subsystem, or null. */
	void* GetPlatformHandle() const;
	void RegisterPeerNotify();
	void UnregisterPeerNotify();
	void ConnectLogin();
	void Finish(bool bSuccess, const FString& Message);
	static FString Redact(const FString& Id);
	/** Installs the RIXE EOS socket subsystem and switches GameNetDriver to NetDriverEOS (rixe.net.EOSP2P=1 only). */
	void EnableP2P();
	/** Restores the previous GameNetDriver definition; the socket subsystem is released one frame later. */
	void DisableP2P();
	/**
	 * EOS P2P client: on a server travel (match restart) the client reconnects at once while the host is still
	 * loading; the host then closes its P2P socket with every peer, which drops the fresh connection and the
	 * client falls back to an offline map. Retries that reconnect (3 tries, 3 s apart). Only a failed
	 * connection attempt is retried (to the EOS host already played with, or when the host side closed the EOS link
	 * while connecting), never a drop during play; at most 3 retries until the next successful connection.
	 */
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type Type, const FString& Error);

	ERixeEOSLoginState State = ERixeEOSLoginState::NotLoggedIn;
	FString ProductUserId;
	FString LastError;
	FString PendingDisplayName;
	/** Epic ID token for the Connect login in progress (empty: device id). Cleared once used. */
	FString PendingEpicToken;
	bool bLoggedInWithEpic = false;
	/** Start-up: waiting for the silent Epic sign-in before the Connect login. */
	bool bWaitingForEpic = false;
	bool bAutoLoginScheduled = false;
	bool bP2PActive = false;
	/** EOS P2P "connection established" notification (host side stale-session cleanup) and its weak pointer. */
	uint64 PeerNotifyId = 0;
	uint64 PeerClosedNotifyId = 0;
	void* PeerNotifyCtx = nullptr;
	FDelegateHandle NetFailureHandle;
	FTimerHandle ReconnectHandle;
	/** Host (FURL::Host, "EOS:<id>") of the connection being retried, retries used and when the last attempt failed. */
	FString ReconnectHost;
	int32 ReconnectTries = 0;
	double ReconnectSince = 0.0;
	/** EOS socket subsystem bound to this login (opaque FSocketSubsystemEOS*, owned here). */
	void* P2PSockets = nullptr;
};
