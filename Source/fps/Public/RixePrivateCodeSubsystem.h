// RIXE phase 3 (private path): shareable private-match code through EOS Lobbies.
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RixePrivateCodeSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRixeCodeResult, bool, bSuccess, const FString&, CodeOrMessage);

/**
 * The host creates an EOS lobby whose id is derived from a short random code (a hash of the code, so the code
 * itself is never published). The lobby is not advertised and cannot be found by search; only someone who
 * knows the code can compute its id and join it with EOS_Lobby_JoinLobbyById. Members then read the lobby
 * attributes: expiry time, build version and the host's direct address, and travel to the host over the
 * existing direct connection path. One lobby seat per guest, so the lobby size limits the number of uses.
 *
 * Needs EOS (anonymous login). Codes contain no personal data: 8 characters from a 32-symbol alphabet
 * (40 random bits). Join attempts are limited to 5 per minute per player. The host revokes the code at expiry,
 * when it stops hosting and on shutdown. With rixe.net.EOSP2P=0 (default) the published address is the host's
 * local IP and port (same LAN, or a forwarded port). With rixe.net.EOSP2P=1 on both sides, a host listening
 * through EOS P2P publishes "[EOS:<its product user id>]" and players connect through EOS NAT traversal/relays.
 */
UCLASS()
class FPS_API URixePrivateCodeSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Guest seats of a code: 6v6 is the standard core size (DECISIONS_ONLINE_MODES_2026-12-03), so host + 11 guests. */
	static constexpr int32 DefaultGuestSeats = 11;

	/** Host: creates a code valid for ValidMinutes (1..240) and MaxUses players (1..15). */
	UFUNCTION(BlueprintCallable, Category = "RIXE|PrivateCode")
	void CreateCode(int32 ValidMinutes = 60, int32 MaxUses = 11);

	/** Host: revokes the current code (destroys the lobby). */
	UFUNCTION(BlueprintCallable, Category = "RIXE|PrivateCode")
	void RevokeCode();

	/** Player: joins the code's lobby and, when valid, travels to the host (PlayerName is sent as ?Name=). */
	UFUNCTION(BlueprintCallable, Category = "RIXE|PrivateCode")
	void JoinWithCode(const FString& Code, const FString& PlayerName);

	/** True when Text is a private code (8 code symbols, no dot or colon) rather than an address. */
	UFUNCTION(BlueprintPure, Category = "RIXE|PrivateCode")
	static bool LooksLikeCode(const FString& Text);

	UFUNCTION(BlueprintPure, Category = "RIXE|PrivateCode")
	FString GetCurrentCode() const { return CurrentCode; }

	/** Chat commands: /code [minutes], /code off, /code show, /code copy, /join CODE. Returns true when handled. */
	UFUNCTION(BlueprintCallable, Category = "RIXE|PrivateCode")
	bool HandleChatCommand(const FString& Msg, FString& OutNote);

	/** Last result, readable by the HUD (French player text). */
	UFUNCTION(BlueprintPure, Category = "RIXE|PrivateCode")
	FString GetLastMessage() const { return LastMessage; }

	UPROPERTY(BlueprintAssignable, Category = "RIXE|PrivateCode")
	FRixeCodeResult OnCodeCreated;

	UPROPERTY(BlueprintAssignable, Category = "RIXE|PrivateCode")
	FRixeCodeResult OnJoinResult;

	// Internal: EOS callbacks.
	void HandleCreated(int32 Result, const FString& LobbyId);
	void HandleUpdated(int32 Result);
	void HandleJoined(int32 Result, const FString& LobbyId);
	/** Host: a member's status changed in a lobby; members on the host's block list are removed. */
	void HandleMemberStatus(const FString& LobbyId, const FString& MemberId, int32 Status);

	static FString MakeCode();
	static FString NormalizeCode(const FString& In);
	/** EOS lobby id for a normalized code (a hash: the code is never published). */
	static FString LobbyIdForCode(const FString& Code);

	/** True when ProductUserId is on the local block list (URixeSafetySubsystem). */
	static bool IsBlockedId(const UGameInstance* GI, const FString& ProductUserId);

	/** Shows an asynchronous message in this game instance's chat box (WBP_RixeHUD.RixeLocalNote). */
	static void ShowLocalNote(const UGameInstance* GI, const FString& Note);

private:
	void* GetLobbyHandle() const;
	void* GetLocalUser() const;
	FString HostAddress() const;
	static FString BuildVersion();
	void FinishCreate(bool bSuccess, const FString& Message);
	void FinishJoin(bool bSuccess, const FString& Message);
	void DestroyLobby(const FString& LobbyId);
	void LeaveJoinedLobby();
	void Watchdog();
	/** Player: after the host had time to remove a blocked member, checks the seat is still held, then travels. */
	void ConfirmJoin();
	void RegisterMemberNotify();
	void UnregisterMemberNotify();

	FString CurrentCode;
	FString CurrentLobbyId;
	FString PendingCode;
	int64 PendingExpiry = 0;
	int64 CurrentExpiry = 0;
	int32 PendingUses = 0;
	FString JoinedLobbyId;
	TArray<double> JoinAttempts;
	FString PendingName;
	FString LastMessage;
	bool bCreateBusy = false;
	bool bJoinBusy = false;
	/** RevokeCode was called while a creation was still in flight: destroy the lobby as soon as it exists. */
	bool bRevokeRequested = false;
	/**
	 * Player side: when a connection to a host fails or drops, a short French explanation (match full, host not
	 * answering, host left, different game version) is shown in the chat box once the player is back on the
	 * offline map. Nothing is shown if the player reconnects first (match restart, EOS P2P retry).
	 */
	void HandleNetworkFailure(UWorld* World, class UNetDriver* NetDriver, ENetworkFailure::Type Type, const FString& Error);
	void DeliverPendingNote();
	FDelegateHandle NetFailureHandle;
	FTimerHandle NoteHandle;
	FString PendingNote;
	double PendingNoteSince = 0.0;

	FTimerHandle WatchdogHandle;
	FTimerHandle ConfirmHandle;
	FString PendingAddress;
	/** EOS member-status notification (host side) and the weak pointer passed to it. */
	uint64 MemberNotifyId = 0;
	void* MemberNotifyCtx = nullptr;
};
