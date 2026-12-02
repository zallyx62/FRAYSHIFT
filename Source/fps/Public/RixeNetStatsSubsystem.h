// RIXE phase 2 item 5: periodic network measurement for the multi-machine tests.
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RixeNetStatsSubsystem.generated.h"

/**
 * When rixe.net.LogStats is above 0, logs every that many seconds one line per
 * network connection of the game world (the server connection on a client, every
 * client connection on a listen host): round-trip time, jitter, packet loss and
 * throughput, as measured by the engine (UNetConnection). Off by default; read-only,
 * it changes nothing in the game or the network traffic. No address is logged, only
 * the connection index (privacy, spec 27.7 and 87.2).
 */
UCLASS()
class URixeNetStatsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	bool Tick(float DeltaTime);

	FTSTicker::FDelegateHandle TickerHandle;
	double NextLogTime = 0.0;
};
