// RIXE test-only console commands (not compiled in Shipping). They drive the private-code flow from the
// command line (-ExecCmds) so a headless host (VM, -nullrhi) and a client can run the EOS P2P test without
// anyone typing /code or /join in the chat. Both wait for the EOS login to finish before acting.
//   rixe.test.host [minutes]  host: after login, reopens the current map as a listen server (so it listens
//                             through EOS P2P when rixe.net.EOSP2P=1), creates a code and writes it to
//                             <ProjectLogDir>/rixe_code.txt (test machines only; the code is never logged).
//   rixe.test.join CODE|file  player: after login, joins with CODE, or with the code read from that file.
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
#include "RixeOnlineSubsystem.h"
#include "RixePrivateCodeSubsystem.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogRixeTest, Log, All);

namespace RixeTest
{
static constexpr double MaxWaitSeconds = 180.0;

static FString CodeFile()
{
	return FPaths::Combine(FPaths::ProjectLogDir(), TEXT("rixe_code.txt"));
}

/** True once the EOS login has finished, whatever the outcome; bOk tells whether it succeeded. */
static bool LoginFinished(const UGameInstance* GI, bool& bOk)
{
	const URixeOnlineSubsystem* Online = GI ? GI->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	if (!Online)
	{
		bOk = false;
		return true;
	}
	const ERixeEOSLoginState State = Online->GetLoginState();
	bOk = State == ERixeEOSLoginState::LoggedIn;
	return State != ERixeEOSLoginState::NotLoggedIn && State != ERixeEOSLoginState::LoggingIn;
}

static bool P2PActive(const UGameInstance* GI)
{
	const URixeOnlineSubsystem* Online = GI ? GI->GetSubsystem<URixeOnlineSubsystem>() : nullptr;
	return Online && Online->IsP2PActive();
}

static void Host(const TArray<FString>& Args, UWorld* World)
{
	TWeakObjectPtr<UGameInstance> WeakGI = World ? World->GetGameInstance() : nullptr;
	const int32 Minutes = Args.Num() > 0 ? FMath::Max(1, FCString::Atoi(*Args[0])) : 30;
	const double Start = FPlatformTime::Seconds();
	IFileManager::Get().Delete(*CodeFile(), false, false, true);
	int32 Stage = 0;	// 0: wait for login, 1: wait for the listen server, 2: wait for the code
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakGI, Minutes, Start, Stage](float) mutable -> bool
	{
		UGameInstance* GI = WeakGI.Get();
		if (!GI || FPlatformTime::Seconds() - Start > MaxWaitSeconds)
		{
			UE_LOG(LogRixeTest, Warning, TEXT("rixe.test.host: gave up (stage %d)"), Stage);
			return false;
		}
		UWorld* W = GI->GetWorld();
		URixePrivateCodeSubsystem* Codes = GI->GetSubsystem<URixePrivateCodeSubsystem>();
		if (Stage == 0)
		{
			bool bOk = false;
			if (!LoginFinished(GI, bOk) || !W)
			{
				return true;
			}
			const FString Map = W->GetOutermost()->GetName();
			UE_LOG(LogRixeTest, Log, TEXT("rixe.test.host: login %s, P2P %s, opening %s?listen"),
				bOk ? TEXT("OK") : TEXT("failed"), P2PActive(GI) ? TEXT("on") : TEXT("off"), *Map);
			if (!bOk)
			{
				return false;
			}
			GEngine->Exec(W, *FString::Printf(TEXT("open %s?listen"), *Map));
			Stage = 1;
			return true;
		}
		if (Stage == 1)
		{
			if (!W || W->GetNetMode() != NM_ListenServer || !W->HasBegunPlay() || !Codes)
			{
				return true;
			}
			Codes->CreateCode(Minutes, URixePrivateCodeSubsystem::DefaultGuestSeats);
			Stage = 2;
			return true;
		}
		const FString Code = Codes ? Codes->GetCurrentCode() : FString();
		if (Code.IsEmpty())
		{
			return true;
		}
		FFileHelper::SaveStringToFile(Code, *CodeFile());
		UE_LOG(LogRixeTest, Log, TEXT("rixe.test.host: code ready (written to %s)"), *CodeFile());
		return false;
	}), 1.0f);
}

static void Join(const TArray<FString>& Args, UWorld* World)
{
	if (Args.Num() < 1)
	{
		UE_LOG(LogRixeTest, Warning, TEXT("Usage: rixe.test.join CODE|file"));
		return;
	}
	TWeakObjectPtr<UGameInstance> WeakGI = World ? World->GetGameInstance() : nullptr;
	const FString Arg = Args[0];
	const double Start = FPlatformTime::Seconds();
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakGI, Arg, Start](float) -> bool
	{
		UGameInstance* GI = WeakGI.Get();
		if (!GI || FPlatformTime::Seconds() - Start > MaxWaitSeconds)
		{
			UE_LOG(LogRixeTest, Warning, TEXT("rixe.test.join: gave up"));
			return false;
		}
		bool bOk = false;
		if (!LoginFinished(GI, bOk))
		{
			return true;
		}
		FString Code = Arg;
		if (Arg.Equals(TEXT("file"), ESearchCase::IgnoreCase) && !FFileHelper::LoadFileToString(Code, *CodeFile()))
		{
			return true;	// the host has not written its code yet
		}
		UE_LOG(LogRixeTest, Log, TEXT("rixe.test.join: login %s, P2P %s, joining"),
			bOk ? TEXT("OK") : TEXT("failed"), P2PActive(GI) ? TEXT("on") : TEXT("off"));
		if (URixePrivateCodeSubsystem* Codes = GI->GetSubsystem<URixePrivateCodeSubsystem>())
		{
			Codes->JoinWithCode(Code.TrimStartAndEnd(), TEXT("Tester"));
		}
		return false;
	}), 1.0f);
}

static FAutoConsoleCommandWithWorldAndArgs HostCmd(TEXT("rixe.test.host"),
	TEXT("Test only: after EOS login, reopen the current map as a listen server, create a private code and write it to Saved/Logs/rixe_code.txt. Args: [minutes]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Host));

static FAutoConsoleCommandWithWorldAndArgs JoinCmd(TEXT("rixe.test.join"),
	TEXT("Test only: after EOS login, join with a private code. Args: CODE | file (read Saved/Logs/rixe_code.txt)"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Join));
}
#endif
