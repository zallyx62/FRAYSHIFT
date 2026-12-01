// RIXE phase 3 (community safety): player state that carries the EOS product user id.
#include "RixePlayerState.h"
#include "Net/UnrealNetwork.h"

void ARixePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARixePlayerState, RixeProductUserId);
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

bool ARixePlayerState::ServerSetProductUserId_Validate(const FString& Id)
{
	// Reject oversized payloads outright; a malformed but short value is ignored in _Implementation.
	return Id.Len() <= 64;
}

void ARixePlayerState::ServerSetProductUserId_Implementation(const FString& Id)
{
	if (IsValidProductUserId(Id))
	{
		RixeProductUserId = Id;
	}
}

void ARixePlayerState::PushProductUserId(const FString& LocalId)
{
	if (IsValidProductUserId(LocalId) && LocalId != RixeProductUserId)
	{
		ServerSetProductUserId(LocalId);
	}
}
