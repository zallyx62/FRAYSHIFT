// RIXE phase 2 item 3 (spec 12 phase 2 item 3, spec 43.3): server-authoritative interactive door.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RixeDoor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class USceneComponent;
class APawn;
class UPrimitiveComponent;

/** Replicated door state. Sent as one struct so the three values always arrive together. */
USTRUCT(BlueprintType)
struct FRixeDoorState
{
	GENERATED_BODY()

	/** True when the door is (or is swinging) open. */
	UPROPERTY(BlueprintReadOnly, Category = "RIXE|Door")
	bool bOpen = false;

	/** +1 or -1: yaw sign of the open position, chosen by the server so the leaf swings away from the user. */
	UPROPERTY()
	int8 OpenSign = 1;

	/** Server world time of the last change (AGameStateBase::GetServerWorldTimeSeconds). */
	UPROPERTY(BlueprintReadOnly, Category = "RIXE|Door")
	double ChangeServerTime = -1000.0;
};

/**
 * Hinged door. The server owns the open/closed state; every machine animates the leaf locally from
 * the replicated state and the server timestamp (the rotation itself is never replicated).
 *
 * Layout: Root -> Hinge (rotates in yaw) -> Leaf. The leaf extends along +X from the hinge, its
 * faces look along +Y/-Y. A user on the +Y side opens it towards -Y and the other way round.
 *
 * No unfair blocking: only while the leaf swings is its Pawn response Overlap instead of Block, so
 * a swinging door never shoves, traps or hurts anyone. It still blocks bullets, visibility and the
 * world. Block is restored at the end of every swing; just before that, the server resolves any
 * pawn inside the leaf: a door that finished closing on a pawn reopens (the pawn is in the
 * doorway), a door that finished opening into a pawn moves that pawn out to the side of the leaf
 * its centre is on (server teleport, then normal movement replication). A finished leaf is never
 * passable. No damage, no invulnerability.
 *
 * Players use it through ARixeCharacter::RixeInteract (server checks reach, line of sight and rate
 * limits). AI-controlled pawns open it on the server by entering AIOpenTrigger when bOpenForAI.
 *
 * All tuning values are provisional Claude defaults (no owner decision record yet), see
 * SUIVI_PHASES_RIXE.md section 57.
 */
UCLASS(Blueprintable)
class FPS_API ARixeDoor : public AActor
{
	GENERATED_BODY()

public:
	ARixeDoor();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// --- Components ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RIXE|Door")
	TObjectPtr<USceneComponent> Root;

	/** Rotation pivot (the hinge line is this component's Z axis). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RIXE|Door")
	TObjectPtr<USceneComponent> Hinge;

	/** Door leaf. Default: Engine cube scaled to 100 x 10 x 210 cm; replace the mesh in a Blueprint child. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RIXE|Door")
	TObjectPtr<UStaticMeshComponent> Leaf;

	/** Server-only zone in which an AI-controlled pawn opens the door (overlaps pawns only). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RIXE|Door")
	TObjectPtr<UBoxComponent> AIOpenTrigger;

	// --- Tuning (provisional Claude defaults) ---
	/** Open angle in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RIXE|Door", meta = (ClampMin = "10", ClampMax = "170"))
	float OpenAngle = 100.f;

	/** Time for a full open or close swing, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RIXE|Door", meta = (ClampMin = "0.05", ClampMax = "2"))
	float SwingDuration = 0.25f;

	/** Server: minimum time between two toggles of this door (anti-spam), in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RIXE|Door", meta = (ClampMin = "0"))
	float MinToggleInterval = 0.3f;

	/** Initial state set by the server at BeginPlay (doors can be left open in the level). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RIXE|Door")
	bool bStartOpen = false;

	/** Locked doors refuse every toggle (players and AI). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RIXE|Door")
	bool bLocked = false;

	/** AI-controlled pawns open the closed door when they enter AIOpenTrigger (server). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RIXE|Door")
	bool bOpenForAI = true;

	// --- Queries ---
	UFUNCTION(BlueprintPure, Category = "RIXE|Door")
	bool RixeIsOpen() const { return DoorState.bOpen; }

	/** True while the leaf is swinging on this machine. */
	UFUNCTION(BlueprintPure, Category = "RIXE|Door")
	bool RixeIsMoving() const { return !FMath::IsNearlyEqual(CurrentYaw, GetTargetYaw(), 0.01f); }

	/** 0 = closed, 1 = fully open (local visual position). */
	UFUNCTION(BlueprintPure, Category = "RIXE|Door")
	float RixeGetOpenAlpha() const { return OpenAngle > 0.f ? FMath::Abs(CurrentYaw) / OpenAngle : 0.f; }

	UFUNCTION(BlueprintPure, Category = "RIXE|Door")
	FRixeDoorState RixeGetDoorState() const { return DoorState; }

	// --- Server ---
	/**
	 * Server: toggle requested by a player. Checks lock and the per-door rate limit; reach, line of
	 * sight and the per-player rate limit are checked by ARixeCharacter before calling this.
	 * Returns true when the door changed state.
	 */
	bool RixeServerToggle(const APawn* User);

	/**
	 * Server (level scripts, game rules): force a state. Ignores the lock and the rate limit.
	 * AwayFrom chooses the swing side (null keeps the last side).
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "RIXE|Door")
	void RixeSetOpen(bool bNewOpen, AActor* AwayFrom);

	/** Called on every machine when the state changes (server: at once; clients: on replication). For sound/VFX. */
	UFUNCTION(BlueprintImplementableEvent, Category = "RIXE|Door")
	void OnRixeDoorStateChanged(bool bNowOpen);

protected:
	UPROPERTY(ReplicatedUsing = OnRep_DoorState)
	FRixeDoorState DoorState;

	UFUNCTION()
	void OnRep_DoorState();

private:
	/** Server: write the new state and apply it locally. */
	void ServerApplyState(bool bNewOpen, const AActor* AwayFrom);

	/** All machines: start moving towards the state, catching up the time already elapsed since the server change. */
	void ApplyStateLocally();

	float GetTargetYaw() const { return DoorState.bOpen ? OpenAngle * DoorState.OpenSign : 0.f; }
	void SetLeafYaw(float Yaw);
	void SetLeafPawnPassThrough(bool bPassThrough);
	/** Leaf box in world space (centre, rotation, half extents) from the mesh bounds and component scale. */
	void GetLeafBox(FVector& OutCenter, FQuat& OutRot, FVector& OutExtent) const;
	/** Pawns whose collision intersects the leaf at its current position. */
	void GatherPawnsInLeaf(TArray<APawn*>& OutPawns) const;
	/** Server: move a pawn out of the finished leaf, to the side its centre is on. */
	void PushPawnOutOfLeaf(APawn* Pawn) const;
	double GetServerTime() const;
	int8 ComputeOpenSign(const AActor* AwayFrom) const;

	UFUNCTION()
	void OnAITriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Server timer: opens the closed door for an AI pawn already standing in the trigger. */
	void ServerCheckAIInTrigger();
	bool TryOpenForAI(AActor* OtherActor);

	float CurrentYaw = 0.f;
	bool bLeafPawnPassThrough = false;
	FTimerHandle AICheckTimer;
};
