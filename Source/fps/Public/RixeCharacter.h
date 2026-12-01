// RIXE phase 2, audit S7: character base that uses URixeCharacterMovement.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RixeCharacter.generated.h"

/** Parent class of BP_FirstPersonCharacter; only swaps the movement component class. */
UCLASS()
class FPS_API ARixeCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ARixeCharacter(const FObjectInitializer& ObjectInitializer);
};
