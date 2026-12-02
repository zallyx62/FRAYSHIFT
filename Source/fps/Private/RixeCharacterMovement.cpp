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

		virtual void Clear() override
		{
			Super::Clear();
			bSavedSprint = false;
			bSavedAds = false;
			SavedStartAdsAlpha = 0.f;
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
			if (bSavedSprint != Other->bSavedSprint || bSavedAds != Other->bSavedAds)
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
			}
		}

		virtual void CombineWith(const FSavedMove_Character* OldMove, ACharacter* C, APlayerController* PC, const FVector& OldStartLocation) override
		{
			Super::CombineWith(OldMove, C, PC, OldStartLocation);
			// The combined move is performed again from the pending move's start: rewind the ADS blend too,
			// otherwise it advances twice and this move records the wrong start value.
			const float StartAlpha = static_cast<const FSavedMove_Rixe*>(OldMove)->SavedStartAdsAlpha;
			SavedStartAdsAlpha = StartAlpha;
			if (URixeCharacterMovement* Move = Cast<URixeCharacterMovement>(C->GetCharacterMovement()))
			{
				Move->RixeAdsAlpha = StartAlpha;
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
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
	// The blend advances with the move's own delta time, so client and server replay the same values.
	const float Step = RixeEffectiveAds()
		? DeltaSeconds / RixeAdsTime
		: -DeltaSeconds / (RixeAdsTime * RixeAdsOutFactor);
	RixeAdsAlpha = FMath::Clamp(RixeAdsAlpha + Step, 0.f, 1.f);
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
