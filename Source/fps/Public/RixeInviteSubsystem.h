// RIXE phase 3 item 1: invitations to a private match (EOS Custom Invites, spec 4, 12 and 27).
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RixeInviteSubsystem.generated.h"

/**
 * Invitations to the host's private match, through EOS Custom Invites (EOS Connect: works with or without an
 * Epic account on the receiving side; the sender picks an Epic friend, so the sender needs the optional Epic
 * account).
 *
 * - /inviter NAME: in a group (/groupe), invites that Epic friend into the group (URixePartySubsystem);
 *   otherwise sends the current private code (/code) of the hosted match to that friend's RIXE identity.
 *   Limits: one invitation per friend per 60 s, 10 per minute in total.
 * - Player: an invitation is shown in the chat box; /accepter joins with the code (the normal code path checks
 *   expiry, version and seats), /refuser drops it and ignores further invitations from that player for 10 min.
 *   Invitations from a blocked player (/block) are dropped silently. An invitation expires after 2 minutes.
 * - The payload is "rixe1:<code>:<name>"; it comes from another player, so only a well-formed code is used and
 *   the name is reduced to 24 letters, digits, '_' or '-'.
 * Nothing is logged that would expose a code or an id in clear.
 */
UCLASS()
class URixeInviteSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Chat commands: /inviter NAME, /accepter, /refuser. Returns true when handled. */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Invite")
	bool HandleChatCommand(const FString& Msg, FString& OutNote);

	/** Host: sends the current private code to these EOS product users (internal and tests). */
	bool InviteProductUsers(const TArray<FString>& ProductUserIds, const FString& Label, FString& OutNote);

	/** True while an invitation waits for /accepter or /refuser. */
	bool HasPendingInvite() const;

	// Internal: EOS callbacks.
	void HandleInviteReceived(const FString& FromId, const FString& InviteId, const FString& Payload);
	void HandleInviteSent(int32 Result, const FString& Label);
	void HandleMappingQueried(int32 Result, const FString& EpicId, const FString& Name);

private:
	void* Platform() const;
	void* LocalUser() const;
	bool Tick(float);
	void Register();
	void Unregister();
	void Finalize(const FString& FromId, const FString& InviteId, bool bAccepted);
	void Note(const FString& Text) const;
	static FString CleanName(const FString& In);

	struct FPending
	{
		FString FromId;
		FString InviteId;
		FString Code;	// private code, or the group's lobby id when bParty
		FString Name;
		bool bParty = false;
		double ReceivedAt = 0.0;
	};
	TArray<FPending> Pending;
	/** Sender product user id -> time until which their invitations are ignored (after /refuser). */
	TMap<FString, double> Muted;
	/** Target product user id -> last invitation time (sender side). */
	TMap<FString, double> LastSent;
	TArray<double> SentTimes;

	FTSTicker::FDelegateHandle TickHandle;
	FString RegisteredFor;
	uint64 ReceivedNotifyId = 0;
	void* NotifyCtx = nullptr;
};
