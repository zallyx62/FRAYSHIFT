#include "RixeDoor.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Period of the server check for AI pawns already inside the trigger (seconds).
	constexpr float RixeDoorAICheckPeriod = 0.25f;
}

ARixeDoor::ARixeDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // ticks only while swinging or settling

	bReplicates = true;
	SetReplicateMovement(false); // the actor does not move; only the state replicates
	SetNetUpdateFrequency(10.f);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(Root);

	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(Hinge);
	Leaf->SetMobility(EComponentMobility::Movable);
	Leaf->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Leaf->SetCanEverAffectNavigation(false); // keep the doorway in the navmesh so bots path through it
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Leaf->SetStaticMesh(CubeMesh.Object);
		// Engine cube is 100 cm, centred: leaf 100 (X) x 10 (Y) x 210 (Z) cm, hinge on its -X edge at floor level.
		Leaf->SetRelativeLocation(FVector(50.f, 0.f, 105.f));
		Leaf->SetRelativeScale3D(FVector(1.f, 0.1f, 2.1f));
	}

	AIOpenTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("AIOpenTrigger"));
	AIOpenTrigger->SetupAttachment(Root);
	AIOpenTrigger->SetRelativeLocation(FVector(50.f, 0.f, 105.f));
	AIOpenTrigger->SetBoxExtent(FVector(60.f, 150.f, 105.f));
	AIOpenTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	AIOpenTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	AIOpenTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	AIOpenTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	AIOpenTrigger->SetGenerateOverlapEvents(true);
	AIOpenTrigger->SetCanEverAffectNavigation(false);
}

void ARixeDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARixeDoor, DoorState);
}

void ARixeDoor::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		if (bStartOpen)
		{
			DoorState.bOpen = true;
			DoorState.OpenSign = 1;
			DoorState.ChangeServerTime = -1000.0; // far in the past: every machine snaps open, no swing at join
		}
		if (bOpenForAI)
		{
			AIOpenTrigger->OnComponentBeginOverlap.AddDynamic(this, &ARixeDoor::OnAITriggerBeginOverlap);
			GetWorldTimerManager().SetTimer(AICheckTimer, this, &ARixeDoor::ServerCheckAIInTrigger, RixeDoorAICheckPeriod, true);
		}
	}
	else
	{
		AIOpenTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision); // server-only logic
	}

	ApplyStateLocally();
}

void ARixeDoor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(AICheckTimer);
	Super::EndPlay(EndPlayReason);
}

double ARixeDoor::GetServerTime() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0;
	}
	const AGameStateBase* GameState = World->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
}

int8 ARixeDoor::ComputeOpenSign(const AActor* AwayFrom) const
{
	if (!AwayFrom)
	{
		return DoorState.OpenSign;
	}
	// Closed frame of the door = actor transform (the hinge sits at the actor origin and only rotates).
	const FVector Local = GetActorTransform().InverseTransformPosition(AwayFrom->GetActorLocation());
	// Positive yaw moves the leaf tip (+X) towards +Y: a user on the +Y side gets a negative yaw.
	return Local.Y >= 0.f ? -1 : 1;
}

bool ARixeDoor::RixeServerToggle(const APawn* User)
{
	if (!HasAuthority() || bLocked)
	{
		return false;
	}
	if (GetServerTime() - DoorState.ChangeServerTime < MinToggleInterval)
	{
		return false; // per-door anti-spam
	}
	ServerApplyState(!DoorState.bOpen, User);
	return true;
}

void ARixeDoor::RixeSetOpen(bool bNewOpen, AActor* AwayFrom)
{
	if (!HasAuthority() || DoorState.bOpen == bNewOpen)
	{
		return;
	}
	ServerApplyState(bNewOpen, AwayFrom);
}

void ARixeDoor::ServerApplyState(bool bNewOpen, const AActor* AwayFrom)
{
	if (bNewOpen)
	{
		DoorState.OpenSign = ComputeOpenSign(AwayFrom);
	}
	DoorState.bOpen = bNewOpen;
	DoorState.ChangeServerTime = GetServerTime();
	ForceNetUpdate();

	ApplyStateLocally();
	OnRixeDoorStateChanged(DoorState.bOpen);
}

void ARixeDoor::OnRep_DoorState()
{
	ApplyStateLocally();
	OnRixeDoorStateChanged(DoorState.bOpen);
}

void ARixeDoor::ApplyStateLocally()
{
	const float Speed = OpenAngle / FMath::Max(SwingDuration, 0.01f);
	// Catch up the time already spent since the server change (latency, late join): every machine
	// ends the swing at about the same server time, and a late joiner snaps to the final position.
	const float Elapsed = static_cast<float>(FMath::Clamp(GetServerTime() - DoorState.ChangeServerTime, 0.0, 10.0));
	if (Elapsed > 0.f)
	{
		CurrentYaw = FMath::FInterpConstantTo(CurrentYaw, GetTargetYaw(), Elapsed, Speed);
	}
	SetLeafYaw(CurrentYaw);

	// Pawns pass through only while the leaf swings; Tick restores Block when it stops.
	SetLeafPawnPassThrough(true);
	SetActorTickEnabled(true);
}

void ARixeDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Target = GetTargetYaw();
	if (!FMath::IsNearlyEqual(CurrentYaw, Target, 0.01f))
	{
		const float Speed = OpenAngle / FMath::Max(SwingDuration, 0.01f);
		CurrentYaw = FMath::FInterpConstantTo(CurrentYaw, Target, DeltaSeconds, Speed);
		SetLeafYaw(CurrentYaw);
		return;
	}

	// Swing finished: the leaf must block pawns again. The server first resolves pawns inside it.
	if (bLeafPawnPassThrough && HasAuthority())
	{
		TArray<APawn*> Inside;
		GatherPawnsInLeaf(Inside);
		if (Inside.Num() > 0)
		{
			if (!DoorState.bOpen)
			{
				// Closed on someone standing in the doorway: reopen (same side), never leave a passable closed door.
				ServerApplyState(true, nullptr);
				return;
			}
			for (APawn* Pawn : Inside)
			{
				PushPawnOutOfLeaf(Pawn);
			}
		}
	}
	SetLeafPawnPassThrough(false);
	SetActorTickEnabled(false);
}

void ARixeDoor::GetLeafBox(FVector& OutCenter, FQuat& OutRot, FVector& OutExtent) const
{
	const FTransform LeafXf = Leaf->GetComponentTransform();
	const UStaticMesh* Mesh = Leaf->GetStaticMesh();
	const FBoxSphereBounds Local = Mesh ? Mesh->GetBounds() : FBoxSphereBounds(FVector::ZeroVector, FVector(50.f), 50.f);
	OutCenter = LeafXf.TransformPosition(Local.Origin);
	OutRot = LeafXf.GetRotation();
	OutExtent = (Local.BoxExtent * LeafXf.GetScale3D()).GetAbs();
}

void ARixeDoor::GatherPawnsInLeaf(TArray<APawn*>& OutPawns) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FVector Center;
	FQuat Rot;
	FVector Extent;
	GetLeafBox(Center, Rot, Extent);
	// 1 cm smaller so a pawn only touching the leaf face does not count.
	const FVector QueryExtent = (Extent - FVector(1.f)).ComponentMax(FVector(0.5f));

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RixeDoorLeaf), false, this);
	World->OverlapMultiByObjectType(Overlaps, Center, Rot, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(QueryExtent), Params);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (APawn* Pawn = Cast<APawn>(Overlap.GetActor()))
		{
			OutPawns.AddUnique(Pawn);
		}
	}
}

void ARixeDoor::PushPawnOutOfLeaf(APawn* Pawn) const
{
	FVector Center;
	FQuat Rot;
	FVector Extent;
	GetLeafBox(Center, Rot, Extent);
	const FVector Normal = Rot.GetAxisY(); // leaf faces look along its local Y
	const FVector PawnLoc = Pawn->GetActorLocation();
	const float D = FVector::DotProduct(PawnLoc - Center, Normal);
	const float Side = D >= 0.f ? 1.f : -1.f;
	const float Clear = Extent.Y + Pawn->GetSimpleCollisionRadius() + 2.f;
	const FVector Target = PawnLoc + Normal * (Side * Clear - D);
	// TeleportTo (with checks) finds a free spot near the target; movement replication updates the clients.
	Pawn->TeleportTo(Target, Pawn->GetActorRotation(), false, false);
}

void ARixeDoor::SetLeafYaw(float Yaw)
{
	Hinge->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));
}

void ARixeDoor::SetLeafPawnPassThrough(bool bPassThrough)
{
	if (bLeafPawnPassThrough == bPassThrough)
	{
		return;
	}
	bLeafPawnPassThrough = bPassThrough;
	Leaf->SetCollisionResponseToChannel(ECC_Pawn, bPassThrough ? ECR_Overlap : ECR_Block);
}

bool ARixeDoor::TryOpenForAI(AActor* OtherActor)
{
	if (!HasAuthority() || !bOpenForAI || bLocked || DoorState.bOpen)
	{
		return false;
	}
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->GetController() || Pawn->IsPlayerControlled())
	{
		return false; // players use RixeInteract
	}
	if (GetServerTime() - DoorState.ChangeServerTime < MinToggleInterval)
	{
		return false;
	}
	ServerApplyState(true, Pawn);
	return true;
}

void ARixeDoor::OnAITriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryOpenForAI(OtherActor);
}

void ARixeDoor::ServerCheckAIInTrigger()
{
	if (DoorState.bOpen || bLocked)
	{
		return;
	}
	TArray<AActor*> Pawns;
	AIOpenTrigger->GetOverlappingActors(Pawns, APawn::StaticClass());
	for (AActor* Actor : Pawns)
	{
		if (TryOpenForAI(Actor))
		{
			return;
		}
	}
}
