// RIXE phase 3 (community safety): player state that carries the EOS product user id.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "RixePlayerState.generated.h"

/**
 * Replicates each player's EOS product user id so other players can report or block a stable identity
 * instead of a display name. The owning client sends its own id once it is logged in; the server only
 * accepts a 32-character hexadecimal value. The id is not secret but must never be shown in the UI.
 */
UCLASS()
class FPS_API ARixePlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	/** Empty in LAN/direct mode (no EOS login). */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "RIXE|EOS")
	FString RixeProductUserId;

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerSetProductUserId(const FString& Id);

	static bool IsValidProductUserId(const FString& Id);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Called on the owning client (by URixeSafetySubsystem's periodic check): sends the local id if it changed. */
	void PushProductUserId(const FString& LocalId);
};
