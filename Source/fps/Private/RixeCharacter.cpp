#include "RixeCharacter.h"
#include "RixeCharacterMovement.h"

ARixeCharacter::ARixeCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<URixeCharacterMovement>(ACharacter::CharacterMovementComponentName))
{
}
