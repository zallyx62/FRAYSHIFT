// RIXE phase 3 item 3: a group of friends that follows its leader from match to match (EOS lobby).
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RixePartySubsystem.generated.h"

/**
 * Private group ("groupe") on an EOS lobby, separate from the match: spec 12 phase 3 item 3 (group creation,
 * invitation, join, launching a match, return, group continuity).
 *
 * - /groupe creates a group (up to 6 players: the standard team size) or shows it; /groupe quitter leaves it.
 * - /inviter NAME, while in a group, invites to the group (URixeInviteSubsystem); /accepter joins it.
 * - When the leader hosts a match and has a private code (/code), the code is published to the group; members
 *   who are not in a match follow automatically through the normal code path (expiry, version, seats and block
 *   checks unchanged). Members already in a match are not pulled out.
 * - The group lives with the game instance, so it survives match restarts and returning to the menu. If the
 *   leader leaves, EOS gives the group to another member (host migration).
 * Nothing is logged that would expose a code or an id in clear.
 */
UCLASS()
class URixePartySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Chat commands: /groupe, /groupe quitter. Returns true when handled. */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Party")
	bool HandleChatCommand(const FString& Msg, FString& OutNote);

	UFUNCTION(BlueprintPure, Category = "RIXE|Party")
	bool IsInParty() const { return !PartyId.IsEmpty(); }

	/** EOS lobby id of the group (empty when not in a group). Internal: invitations carry it. */
	FString GetPartyId() const { return PartyId; }

	/** Creates a group led by the local player. */
	void CreateParty(FString& OutNote);

	/** Joins a group by its EOS lobby id (from an accepted invitation). */
	void JoinParty(const FString& LobbyId, const FString& FromName);

	void LeaveParty();

	// Internal: EOS callbacks.
	void HandleCreated(int32 Result, const FString& LobbyId);
	void HandleJoined(int32 Result, const FString& LobbyId);
	void HandleUpdateReceived(const FString& LobbyId);
	void HandleAttributeSet(int32 Result);

	static bool LooksLikeLobbyId(const FString& Id);

private:
	void* LobbyHandle() const;
	void* LocalUser() const;
	bool Tick(float);
	void RegisterNotify();
	void UnregisterNotify();
	/** Reads owner, member count and the published match code; returns false when the group is gone. */
	bool ReadParty(FString& OutOwner, int32& OutMembers, FString& OutCode) const;
	void PublishMatchCode(const FString& Code);
	void FollowLeader(const FString& Code);
	void Note(const FString& Text) const;

	FString PartyId;
	bool bBusy = false;
	FString PublishedCode;
	bool bPublishing = false;
	FString FollowedCode;
	FString PendingFromName;
	FTSTicker::FDelegateHandle TickHandle;
	uint64 UpdateNotifyId = 0;
	void* NotifyCtx = nullptr;
};
