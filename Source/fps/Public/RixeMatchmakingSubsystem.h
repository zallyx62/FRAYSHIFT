// RIXE phase 4 item 1 (internal prototype): public lobby with automatic launch, inspired by the BO2 principle
// (spec 12 phase 4, spec 26: gather in a lobby, then a collective automatic launch).
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RixeMatchmakingSubsystem.generated.h"

/**
 * /jouer: finds a public lobby of the current playlist (team deathmatch 6v6, same build version) with free
 * seats, or creates one. The lobby owner becomes the host:
 * - countdown (rixe.mm.Countdown, default 30 s) once the minimum of players is there (rixe.mm.MinPlayers,
 *   default 2); the countdown stops if the lobby falls below the minimum; immediate launch at 12 players;
 * - launch: the lobby stops being listed, the owner hosts the pilot map and creates a private code, which is
 *   published to the lobby members only; members follow through the normal code path (expiry, version, seats,
 *   block checks); bots fill the free seats as in any match.
 * - two lone lobbies created at the same time merge (the one with the larger id moves to the other).
 * Internal prototype, not public matchmaking: EOS P2P only (rixe.net.EOSP2P=1), so a stranger never receives
 * the host's IP address; no region/latency rules, no backfill, no lobby screen (chat notes only).
 */
UCLASS()
class URixeMatchmakingSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Chat commands: /jouer (find or create a public lobby, or show it), /jouer quitter. */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Matchmaking")
	bool HandleChatCommand(const FString& Msg, FString& OutNote);

	UFUNCTION(BlueprintPure, Category = "RIXE|Matchmaking")
	bool IsInPublicLobby() const { return !LobbyId.IsEmpty(); }

	void StartSearch(FString& OutNote);
	void Leave();

	// Internal: EOS callbacks.
	void HandleSearchDone(int32 Result, void* SearchHandle, bool bMergeCheck);
	void HandleCreated(int32 Result, const FString& NewLobbyId);
	void HandleJoined(int32 Result, const FString& JoinedLobbyId);
	void HandleUpdated(int32 Result);

private:
	enum class EStage : uint8 { Idle, Searching, Creating, Joining, Waiting, Launching, Launched };

	void* LobbyHandle() const;
	void* LocalUser() const;
	bool Tick(float);
	void Find(bool bMergeCheck);
	void Create();
	bool ReadLobby(FString& OutOwner, int32& OutMembers, FString& OutState, FString& OutCode) const;
	void SetAttributes(const FString& State, const FString& Code);
	void OwnerTick(int32 Members, const FString& State);
	void MemberTick(const FString& Code);
	void DestroyOrLeave(bool bDestroy);
	void Note(const FString& Text) const;
	static FString Bucket();

	EStage Stage = EStage::Idle;
	FString LobbyId;
	double CountdownEnd = 0.0;
	double JoinedAt = 0.0;
	double LastMergeCheck = 0.0;
	double LastWaitNote = 0.0;
	double LaunchedAt = 0.0;
	FString PublishedCode;
	FString FollowedCode;
	int32 LastMembers = 0;
	bool bAttrBusy = false;
	FTSTicker::FDelegateHandle TickHandle;
};
