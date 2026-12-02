#include "RixeNetStatsSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/NetConnection.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"

DEFINE_LOG_CATEGORY_STATIC(LogRixeNet, Log, All);

static TAutoConsoleVariable<float> CVarRixeNetLogStats(
	TEXT("rixe.net.LogStats"),
	0.f,
	TEXT("Seconds between network measurement log lines (RTT, jitter, loss, throughput) per connection. 0 = off."),
	ECVF_Default);

void URixeNetStatsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Check once a second whether logging is due, so the CVar can be changed at run time.
	TickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &URixeNetStatsSubsystem::Tick), 1.0f);
}

void URixeNetStatsSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
	Super::Deinitialize();
}

static void LogConnection(const TCHAR* Role, int32 Index, const UNetConnection* Conn)
{
	UE_LOG(LogRixeNet, Log,
		TEXT("NetStats role=%s conn=%d rtt_ms=%.1f jitter_ms=%.1f in_loss_pct=%.2f out_loss_pct=%.2f in_lost=%d out_lost=%d in_pkts=%d out_pkts=%d in_Bps=%d out_Bps=%d"),
		Role, Index,
		Conn->AvgLag * 1000.f,
		Conn->GetAverageJitterInMS(),
		Conn->GetInLossPercentage().GetAvgLossPercentage() * 100.f,
		Conn->GetOutLossPercentage().GetAvgLossPercentage() * 100.f,
		Conn->InTotalPacketsLost, Conn->OutTotalPacketsLost,
		Conn->InTotalPackets, Conn->OutTotalPackets,
		Conn->InBytesPerSecond, Conn->OutBytesPerSecond);
}

bool URixeNetStatsSubsystem::Tick(float /*DeltaTime*/)
{
	const float Interval = CVarRixeNetLogStats.GetValueOnGameThread();
	if (Interval <= 0.f)
	{
		return true;
	}
	const double Now = FPlatformTime::Seconds();
	if (Now < NextLogTime)
	{
		return true;
	}
	NextLogTime = Now + Interval;

	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const UNetDriver* Driver = World ? World->GetNetDriver() : nullptr;
	if (!Driver)
	{
		return true;
	}
	if (const UNetConnection* Server = Driver->ServerConnection)
	{
		LogConnection(TEXT("client"), 0, Server);
	}
	for (int32 i = 0; i < Driver->ClientConnections.Num(); ++i)
	{
		if (const UNetConnection* Conn = Driver->ClientConnections[i])
		{
			LogConnection(TEXT("host"), i, Conn);
		}
	}
	return true;
}
