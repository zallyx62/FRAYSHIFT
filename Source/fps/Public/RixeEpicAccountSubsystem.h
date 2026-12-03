// RIXE phase 3: optional Epic account sign-in (Epic Account Services), owner decision of 3 Dec 2026
// (DECISIONS_ONLINE_MODES_2026-12-03.md section 1). Playing without an Epic account stays the default.
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RixeEpicAccountSubsystem.generated.h"

UENUM(BlueprintType)
enum class ERixeEpicState : uint8
{
	SignedOut,
	SigningIn,
	SignedIn,
	Unavailable	// EOS is not the active online subsystem
};

USTRUCT(BlueprintType)
struct FRixeEpicFriend
{
	GENERATED_BODY()

	/** Epic display name (may be empty until EOS returns it). */
	UPROPERTY(BlueprintReadOnly, Category = "RIXE|Epic")
	FString DisplayName;

	/** True when the friend is online (any Epic product). */
	UPROPERTY(BlueprintReadOnly, Category = "RIXE|Epic")
	bool bOnline = false;

	/** True when the friend is in RIXE and shares a joinable private code. */
	UPROPERTY(BlueprintReadOnly, Category = "RIXE|Epic")
	bool bJoinable = false;

	/** Presence text shown to friends (for example "RIXE : en partie"). */
	UPROPERTY(BlueprintReadOnly, Category = "RIXE|Epic")
	FString Status;

	/** Epic account id (internal, never displayed). */
	FString AccountId;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRixeEpicResult, bool, bSuccess, const FString&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FRixeEpicFriendsChanged);

/**
 * Optional Epic account on top of the anonymous EOS identity of URixeOnlineSubsystem.
 *
 * - SignIn(): EOS_Auth_Login (persistent token first, then the Epic account portal), scopes basic profile,
 *   friends list and presence. The Epic ID token is then linked to the player's current EOS product user
 *   (EOS_Connect_LinkAccount), so blocks, reports and progression keep the same identity. When the Epic account
 *   already belongs to another product user, that one is used from the next start.
 * - The choice is remembered (Saved/RixeEpic.txt, use_epic_account=1): the next start signs in
 *   silently with the stored Epic refresh token, and falls back to the anonymous identity on any failure.
 * - Friends: Epic friends list, their presence and whether they share a joinable private code.
 * - Presence: "RIXE : au menu / en partie"; when the local player hosts with a private code and code sharing
 *   is on (/presence on, default), the code is put in the Epic join info, visible to Epic friends only,
 *   so they can join with /rejoindre <name> or from the Epic overlay.
 * - SignOut(): forgets the stored token and the choice; the anonymous identity keeps working.
 * Nothing here is required to play, host or join by code. No token is logged.
 */
UCLASS()
class URixeEpicAccountSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Interactive sign-in (persistent token, then the Epic account portal). */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Epic")
	void SignIn();

	/** Signs out, deletes the stored Epic token and stops using the Epic account at start-up. */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Epic")
	void SignOut();

	UFUNCTION(BlueprintPure, Category = "RIXE|Epic")
	ERixeEpicState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "RIXE|Epic")
	FString GetDisplayName() const { return DisplayName; }

	UFUNCTION(BlueprintPure, Category = "RIXE|Epic")
	TArray<FRixeEpicFriend> GetFriends() const { return Friends; }

	/** Re-reads the friends list and their presence. */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Epic")
	void RefreshFriends();

	/** Joins a friend's match through the private code in their Epic join info. Name: display name prefix. */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Epic")
	bool JoinFriend(const FString& Name, FString& OutNote);

	/** Finds an Epic friend by display name (exact, else unique prefix). False with a player message otherwise. */
	bool FindFriend(const FString& Name, FString& OutAccountId, FString& OutDisplayName, FString& OutNote) const;

	/** Whether the private code of a hosted match is shared with Epic friends (default on). */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Epic")
	void SetShareCodeWithFriends(bool bShare);

	/** Chat commands: /epic, /epic off, /amis, /rejoindre NAME, /presence on|off. Returns true when handled. */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Epic")
	bool HandleChatCommand(const FString& Msg, FString& OutNote);

	/** Start-up: true when the player chose the Epic account in an earlier session. */
	static bool IsPreferred();

	/**
	 * Start-up (called by URixeOnlineSubsystem): silent sign-in with the stored token. Done(true, Jwt) gives the
	 * Epic ID token for EOS Connect; Done(false, "") means: use the anonymous identity.
	 */
	void SilentSignIn(TFunction<void(bool, const FString&)> Done);

	UPROPERTY(BlueprintAssignable, Category = "RIXE|Epic")
	FRixeEpicResult OnSignInComplete;

	UPROPERTY(BlueprintAssignable, Category = "RIXE|Epic")
	FRixeEpicFriendsChanged OnFriendsChanged;

	// Internal: EOS callbacks.
	void HandleAuthLogin(int32 Result, void* AccountId, bool bPersistentAttempt);
	void HandleLinkLogin(int32 Result, void* ProductUserId, void* ContinuanceToken);
	void HandleLinked(int32 Result);
	void HandleFriendsQueried(int32 Result);
	void HandleFriendInfo(const FString& FriendId);
	void HandleJoinAccepted(const FString& JoinInfo);
	void AcknowledgeUiEvent(uint64 UiEventId);

private:
	void* Platform() const;
	void StartAuthLogin(bool bPersistent);
	void FinishSignIn(bool bSuccess, const FString& Message);
	FString CopyEpicIdToken() const;
	void LinkToProductUser();
	void UpdatePresence();
	void OnPresenceTick();
	void RegisterNotifies();
	void UnregisterNotifies();
	static void SetPreferred(bool bUse);
	static FString Redact(const FString& Id);

	ERixeEpicState State = ERixeEpicState::SignedOut;
	bool bInteractive = false;
	FString EpicAccountId;
	FString DisplayName;
	TArray<FRixeEpicFriend> Friends;
	TFunction<void(bool, const FString&)> SilentDone;
	bool bShareCode = true;
	bool bSelfInfoQueried = false;
	/** Presence last sent (status text and join info), to send only changes. */
	FString SentRichText;
	FString SentJoinInfo;
	FTSTicker::FDelegateHandle PresenceTicker;
	uint64 JoinAcceptedNotifyId = 0;
	uint64 FriendsNotifyId = 0;
	uint64 PresenceNotifyId = 0;
	void* NotifyCtx = nullptr;
};
