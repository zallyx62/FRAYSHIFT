#include "RixeCharacterMovement.h"
#include "GameFramework/Character.h"

namespace
{
	// Custom flag bits of FSavedMove_Character (FLAG_Custom_0 and FLAG_Custom_1).
	constexpr uint8 RixeFlagSprint = FSavedMove_Character::FLAG_Custom_0;
	constexpr uint8 RixeFlagAds = FSavedMove_Character::FLAG_Custom_1;

	class FSavedMove_Rixe : public FSavedMove_Character
	{
	public:
		using Super = FSavedMove_Character;

		bool bSavedSprint = false;
		bool bSavedAds = false;
		float SavedStartAdsAlpha = 0.f;
		// Slide state at the start of the move (restored for combined moves and replays).
		bool bSavedStartSliding = false;
		float SavedStartSlideElapsed = 0.f;
		float SavedStartSlideCooldown = 0.f;

		void SaveSlideStart(const URixeCharacterMovement& Move)
		{
			bSavedStartSliding = Move.bRixeSliding;
			SavedStartSlideElapsed = Move.RixeSlideElapsed;
			SavedStartSlideCooldown = Move.RixeSlideCooldownLeft;
		}

		void RestoreSlideStart(URixeCharacterMovement& Move) const
		{
			Move.bRixeSliding = bSavedStartSliding;
			Move.RixeSlideElapsed = SavedStartSlideElapsed;
			Move.RixeSlideCooldownLeft = SavedStartSlideCooldown;
		}

		virtual void Clear() override
		{
			Super::Clear();
			bSavedSprint = false;
			bSavedAds = false;
			SavedStartAdsAlpha = 0.f;
			bSavedStartSliding = false;
			SavedStartSlideElapsed = 0.f;
			SavedStartSlideCooldown = 0.f;
		}

		virtual uint8 GetCompressedFlags() const override
		{
			uint8 Result = Super::GetCompressedFlags();
			if (bSavedSprint) { Result |= RixeFlagSprint; }
			if (bSavedAds) { Result |= RixeFlagAds; }
			return Result;
		}

		virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override
		{
			const FSavedMove_Rixe* Other = static_cast<const FSavedMove_Rixe*>(NewMove.Get());
			if (bSavedSprint != Other->bSavedSprint || bSavedAds != Other->bSavedAds
				|| bSavedStartSliding || Other->bSavedStartSliding)
			{
				return false;
			}
			return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
		}

		virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override
		{
			Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);
			if (const URixeCharacterMovement* Move = Cast<URixeCharacterMovement>(C->GetCharacterMovement()))
			{
				bSavedSprint = Move->bRixeWantsSprint;
				bSavedAds = Move->bRixeWantsAds;
				SavedStartAdsAlpha = Move->RixeAdsAlpha;
				SaveSlideStart(*Move);
			}
		}

		virtual void CombineWith(const FSavedMove_Character* OldMove, ACharacter* C, APlayerController* PC, const FVector& OldStartLocation) override
		{
			Super::CombineWith(OldMove, C, PC, OldStartLocation);
			// The combined move is performed again from the pending move's start: rewind the ADS blend too,
			// otherwise it advances twice and this move records the wrong start value.
			const FSavedMove_Rixe* Old = static_cast<const FSavedMove_Rixe*>(OldMove);
			SavedStartAdsAlpha = Old->SavedStartAdsAlpha;
			bSavedStartSliding = Old->bSavedStartSliding;
			SavedStartSlideElapsed = Old->SavedStartSlideElapsed;
			SavedStartSlideCooldown = Old->SavedStartSlideCooldown;
			if (URixeCharacterMovement* Move = Cast<URixeCharacterMovement>(C->GetCharacterMovement()))
			{
				Move->RixeAdsAlpha = SavedStartAdsAlpha;
				RestoreSlideStart(*Move);
			}
		}

		virtual void PrepMoveFor(ACharacter* C) override
		{
			Super::PrepMoveFor(C);
			if (URixeCharacterMovement* Move = Cast<URixeCharacterMovement>(C->GetCharacterMovement()))
			{
				// Replays after a correction start from the blend value this move started with.
				Move->bRixeWantsSprint = bSavedSprint;
				Move->bRixeWantsAds = bSavedAds;
				Move->RixeAdsAlpha = SavedStartAdsAlpha;
				RestoreSlideStart(*Move);
			}
		}
	};

	class FNetworkPredictionData_Client_Rixe : public FNetworkPredictionData_Client_Character
	{
	public:
		explicit FNetworkPredictionData_Client_Rixe(const UCharacterMovementComponent& ClientMovement)
			: FNetworkPredictionData_Client_Character(ClientMovement)
		{
		}

		virtual FSavedMovePtr AllocateNewMove() override
		{
			return FSavedMovePtr(new FSavedMove_Rixe());
		}
	};
}

URixeCharacterMovement::URixeCharacterMovement()
{
}

void URixeCharacterMovement::RixeSetMoveInputs(bool bSprint, bool bAds, bool bSprintBlocked, float MoveMul, float AdsTime)
{
	bRixeSpeedControl = true;
	bRixeSprintBlocked = bSprintBlocked;
	RixeMoveMul = MoveMul > 0.f ? MoveMul : 1.f;
	RixeAdsTime = FMath::Max(AdsTime, 0.01f);

	const APawn* Pawn = PawnOwner;
	if (Pawn && Pawn->IsLocallyControlled())
	{
		bRixeWantsSprint = bSprint;
		bRixeWantsAds = bAds;
		bRixeSrvSprintAllowed = true;
		bRixeSrvAds = false;
	}
	else
	{
		// Server copy of a remote player: intent comes from the moves, this is the server's own view.
		bRixeSrvSprintAllowed = bSprint && !bSprintBlocked;
		bRixeSrvAds = bAds;
	}
}

bool URixeCharacterMovement::RixeEffectiveAds() const
{
	return bRixeWantsAds || bRixeSrvAds;
}

bool URixeCharacterMovement::RixeSprintActive() const
{
	if (!bRixeWantsSprint || !bRixeSrvSprintAllowed || bRixeSprintBlocked || RixeEffectiveAds())
	{
		return false;
	}
	// Forward-only rule (same test as BP RixeSprintDirOk): moving within 45 degrees of facing.
	const FVector Vel2D(Velocity.X, Velocity.Y, 0.f);
	if (Vel2D.Size() < RixeSprintDirMinSpeed || !UpdatedComponent)
	{
		return true;
	}
	return FVector::DotProduct(Vel2D.GetSafeNormal(), UpdatedComponent->GetForwardVector()) >= 0.7071f;
}

float URixeCharacterMovement::GetMaxSpeed() const
{
	const bool bGroundOrAir = MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking || MovementMode == MOVE_Falling;
	if (bRixeSliding)
	{
		return RixeSlideMaxSpeed;
	}
	if (!bRixeSpeedControl || !bGroundOrAir || IsCrouching())
	{
		return Super::GetMaxSpeed();
	}
	const float Base = RixeSprintActive() ? RixeSprintSpeed : RixeWalkSpeed;
	return FMath::Lerp(Base, RixeAdsSpeed, FMath::Clamp(RixeAdsAlpha, 0.f, 1.f)) * RixeMoveMul;
}

bool URixeCharacterMovement::ClientUpdatePositionAfterServerUpdate()
{
	// Replaying saved moves writes their old sprint/ADS intent; the player's current intent must survive.
	const bool bSprint = bRixeWantsSprint;
	const bool bAds = bRixeWantsAds;
	const bool bResult = Super::ClientUpdatePositionAfterServerUpdate();
	bRixeWantsSprint = bSprint;
	bRixeWantsAds = bAds;
	return bResult;
}

void URixeCharacterMovement::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bRixeWantsSprint = (Flags & RixeFlagSprint) != 0;
	bRixeWantsAds = (Flags & RixeFlagAds) != 0;
}

void URixeCharacterMovement::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	// Simulated proxies get crouch and velocity by replication; only the owner and the server run the slide.
	const bool bRunsSlide = CharacterOwner && CharacterOwner->GetLocalRole() != ROLE_SimulatedProxy;
	// Evaluated before Super crouches: crouch pressed while still standing and sprinting.
	const bool bCouldSlide = bRunsSlide && bRixeSpeedControl && !bRixeSliding && RixeSlideCooldownLeft <= 0.f
		&& bWantsToCrouch && !IsCrouching() && IsMovingOnGround() && RixeSprintActive()
		&& FVector(Velocity.X, Velocity.Y, 0.f).Size() >= RixeSlideMinStartSpeed;

	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
	// The blend advances with the move's own delta time, so client and server replay the same values.
	const float Step = RixeEffectiveAds()
		? DeltaSeconds / RixeAdsTime
		: -DeltaSeconds / (RixeAdsTime * RixeAdsOutFactor);
	RixeAdsAlpha = FMath::Clamp(RixeAdsAlpha + Step, 0.f, 1.f);

	if (bRunsSlide)
	{
		RixeUpdateSlide(DeltaSeconds, bCouldSlide);
	}
}

void URixeCharacterMovement::RixeUpdateSlide(float DeltaSeconds, bool bCouldSlide)
{
	const float Speed2D = FVector(Velocity.X, Velocity.Y, 0.f).Size();
	if (bRixeSliding)
	{
		RixeSlideElapsed += DeltaSeconds;
		// Releasing crouch, leaving the ground, slowing down or the time limit ends the slide.
		if (!IsCrouching() || !IsMovingOnGround() || Speed2D < RixeSlideEndSpeed || RixeSlideElapsed >= RixeSlideMaxTime)
		{
			RixeEndSlide();
		}
		return;
	}

	RixeSlideCooldownLeft = FMath::Max(RixeSlideCooldownLeft - DeltaSeconds, 0.f);
	if (bCouldSlide && IsCrouching() && Speed2D > KINDA_SMALL_NUMBER)
	{
		bRixeSliding = true;
		RixeSlideElapsed = 0.f;
		const float EntrySpeed = FMath::Max(Speed2D, FMath::Min(Speed2D * RixeSlideBoost, RixeSlideMaxSpeed));
		const float Scale = EntrySpeed / Speed2D;
		Velocity.X *= Scale;
		Velocity.Y *= Scale;
	}
}

void URixeCharacterMovement::RixeEndSlide()
{
	bRixeSliding = false;
	RixeSlideElapsed = 0.f;
	RixeSlideCooldownLeft = RixeSlideCooldown;
}

void URixeCharacterMovement::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (!bRixeSliding || !IsMovingOnGround() || HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocity())
	{
		Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
		return;
	}

	// Slide: constant deceleration, limited steering towards the input direction, no speed gain from input.
	FVector Vel2D(Velocity.X, Velocity.Y, 0.f);
	float Speed = Vel2D.Size();
	if (Speed <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	FVector Dir = Vel2D / Speed;
	const FVector Accel2D(Acceleration.X, Acceleration.Y, 0.f);
	if (!Accel2D.IsNearlyZero())
	{
		const FVector Wanted = Accel2D.GetSafeNormal();
		const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(Dir, Wanted), -1.f, 1.f));
		const float MaxStep = FMath::DegreesToRadians(RixeSlideSteerRate) * DeltaTime;
		if (Angle > KINDA_SMALL_NUMBER)
		{
			const float Sign = FVector::CrossProduct(Dir, Wanted).Z >= 0.f ? 1.f : -1.f;
			Dir = Dir.RotateAngleAxisRad(Sign * FMath::Min(Angle, MaxStep), FVector::UpVector);
		}
	}
	Speed = FMath::Max(Speed - RixeSlideDecel * DeltaTime, 0.f);
	Velocity.X = Dir.X * Speed;
	Velocity.Y = Dir.Y * Speed;
}

FNetworkPredictionData_Client* URixeCharacterMovement::GetPredictionData_Client() const
{
	if (ClientPredictionData == nullptr)
	{
		URixeCharacterMovement* MutableThis = const_cast<URixeCharacterMovement*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_Rixe(*this);
	}
	return ClientPredictionData;
}
