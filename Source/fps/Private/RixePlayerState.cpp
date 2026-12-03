// RIXE phase 3 (community safety): player state that carries the EOS product user id.
#include "RixePlayerState.h"
#include "Net/UnrealNetwork.h"
#include "RixeOnlineSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"

void ARixePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARixePlayerState, RixeProductUserId);
}

void ARixePlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);
	if (ARixePlayerState* Next = Cast<ARixePlayerState>(PlayerState))
	{
		Next->RixeProductUserId = RixeProductUserId;
	}
	// Seamless match restart: the engine keeps a remote player's replaced controller until the client has
	// swapped, and picks the new controller's team before that. The old one must no longer count as a team
	// member (BP_ShooterGameMode.RixeAssignTeam), or a player is balanced against their own past self.
	AController* Replaced = Cast<APlayerController>(GetOwner());
	const AActor* NextOwner = PlayerState ? PlayerState->GetOwner() : nullptr;
	if (Replaced && Cast<APlayerController>(NextOwner) && NextOwner != Replaced)
	{
		if (const FBoolProperty* Assigned = FindFProperty<FBoolProperty>(Replaced->GetClass(), TEXT("bTeamAssigned")))
		{
			Assigned->SetPropertyValue_InContainer(Replaced, false);
		}
	}
}

bool ARixePlayerState::IsValidProductUserId(const FString& Id)
{
	if (Id.Len() != 32)
	{
		return false;
	}
	for (const TCHAR C : Id)
	{
		if (!FChar::IsHexDigit(C))
		{
			return false;
		}
	}
	return true;
}

bool ARixePlayerState::ServerSetProductUserId_Validate(const FString& Id, const FString& IdToken)
{
	// Reject oversized payloads outright; malformed but short values are ignored in _Implementation.
	return Id.Len() <= 64 && IdToken.Len() <= 8192;
}

bool ARixePlayerState::IsIdHeldByOtherPlayer(const FString& Id) const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!GS)
	{
		return false;
	}
	for (const APlayerState* Other : GS->PlayerArray)
	{
		const ARixePlayerState* R = Cast<ARixePlayerState>(Other);
		if (R && R != this && R->RixeProductUserId.Equals(Id, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

void ARixePlayerState::ServerSetProductUserId_Implementation(const FString& Id, const FString& IdToken)
{
	constexpr int32 MaxVerifyRequests = 5;
	if (!IsValidProductUserId(Id) || IdToken.IsEmpty() || bVerifyPending || VerifyRequests >= MaxVerifyRequests
		|| Id.Equals(RixeProductUserId, ESearchCase::IgnoreCase) || IsIdHeldByOtherPlayer(Id))
	{
		return;
	}
	const UGameInstance* GI = GetGameInstance();
	const URixeOnlineSubsystem* EOS = GI ? GI->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	if (!EOS)
	{
		return;
	}
	++VerifyRequests;
	TWeakObjectPtr<ARixePlayerState> WeakThis(this);
	bVerifyPending = EOS->VerifyIdToken(Id, IdToken, [WeakThis, Id](bool bValid)
	{
		ARixePlayerState* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}
		Self->bVerifyPending = false;
		if (bValid && !Self->IsIdHeldByOtherPlayer(Id))
		{
			Self->RixeProductUserId = Id;
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("RIXE: rejected an EOS product user id claim (token not valid for it, or id already in use)."));
		}
	});
}

void ARixePlayerState::PushProductUserId(const FString& LocalId, const FString& IdToken)
{
	constexpr int32 MaxSends = 3;
	if (!IsValidProductUserId(LocalId) || IdToken.IsEmpty() || LocalId == RixeProductUserId)
	{
		return;
	}
	if (LocalId != LastSentId)
	{
		LastSentId = LocalId;
		SendCount = 0;
	}
	if (SendCount < MaxSends)
	{
		++SendCount;
		ServerSetProductUserId(LocalId, IdToken);
	}
}
