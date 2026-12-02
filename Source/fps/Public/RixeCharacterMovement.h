// RIXE phase 2, audit S7 (owner approval 1 Dec 2026): movement speed predicted inside CharacterMovement.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "RixeCharacterMovement.generated.h"

/**
 * Character movement whose maximum speed follows RIXE sprint and ADS rules inside the
 * CharacterMovement prediction loop, instead of a MaxWalkSpeed value changed by RPC.
 *
 * The owning client sends its sprint and aim intent with every saved move (custom compressed
 * flags), and both machines advance the ADS blend with the move's own delta time, so the server
 * replays exactly what the client predicted. The server still applies its own rules: sprint only
 * when its copy of the pawn allows it, and aiming speed when either side says the player aims.
 *
 * Only active after Blueprint calls RixeSetMoveInputs (bots keep the engine behaviour).
 * Rules and values: DECISIONS_GAMEPLAY_2026-11-25.md sections 1 and 3.
 */
UCLASS(ClassGroup = Movement, meta = (BlueprintSpawnableComponent))
class FPS_API URixeCharacterMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	URixeCharacterMovement();

	/**
	 * Called by Blueprint whenever sprint, aim or the weapon changes, on the owning client and on the server.
	 * On the locally controlled pawn the booleans are the player's intent (sent with each move).
	 * On the server copy of a remote pawn they are the server's own view, used to validate the intent.
	 */
	UFUNCTION(BlueprintCallable, Category = "RIXE|Movement")
	void RixeSetMoveInputs(bool bSprint, bool bAds, bool bSprintBlocked, float MoveMul, float AdsTime);

	/** Current ADS blend used for speed (0 = hip, 1 = fully aimed). */
	UFUNCTION(BlueprintPure, Category = "RIXE|Movement")
	float RixeGetAdsAlpha() const { return RixeAdsAlpha; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RIXE|Movement")
	float RixeWalkSpeed = 600.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RIXE|Movement")
	float RixeSprintSpeed = 900.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RIXE|Movement")
	float RixeAdsSpeed = 420.f;

	/** Aim-out takes this fraction of the aim-in time (decision record: 0.85). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RIXE|Movement")
	float RixeAdsOutFactor = 0.85f;

	/** Minimum horizontal speed below which the forward-only sprint check is skipped. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RIXE|Movement")
	float RixeSprintDirMinSpeed = 50.f;

	// Intent carried by saved moves (client sets it, server reads it from the move flags).
	bool bRixeWantsSprint = false;
	bool bRixeWantsAds = false;

	// Server-side view for remote pawns (true/false defaults keep the local pawn unaffected).
	bool bRixeSrvSprintAllowed = true;
	bool bRixeSrvAds = false;

	bool bRixeSprintBlocked = false;
	bool bRixeSpeedControl = false;
	float RixeMoveMul = 1.f;
	float RixeAdsTime = 0.27f;
	float RixeAdsAlpha = 0.f;

	virtual float GetMaxSpeed() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual bool ClientUpdatePositionAfterServerUpdate() override;
	virtual class FNetworkPredictionData_Client* GetPredictionData_Client() const override;

	bool RixeEffectiveAds() const;
	bool RixeSprintActive() const;
};
