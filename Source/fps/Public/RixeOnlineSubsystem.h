// RIXE phase 3: anonymous EOS identity (EOS Connect with a device id), owner decision 1 Dec 2026.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RixeOnlineSubsystem.generated.h"

UENUM(BlueprintType)
enum class ERixeEOSLoginState : uint8
{
	NotLoggedIn,
	LoggingIn,
	LoggedIn,
	Failed,
	Unavailable	// EOS is not the active online subsystem (LAN/direct mode)
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FRixeEOSLoginComplete, bool, bSuccess, const FString&, Message);

/**
 * Logs the local player into EOS Game Services without an Epic account:
 * EOS_Connect_CreateDeviceId (once per OS user and machine), EOS_Connect_Login with
 * EOS_ECT_DEVICEID_ACCESS_TOKEN, and EOS_Connect_CreateUser on first use.
 *
 * It reuses the EOS platform created by OnlineSubsystemEOS, so it only works when
 * DefaultPlatformService=EOS (local Config/UserEngine.ini). Without EOS the state is
 * Unavailable and the game keeps its LAN/direct path. No credential is logged; the
 * product user id is logged in redacted form only.
 */
UCLASS()
class URixeOnlineSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Starts the anonymous login. DisplayName is informational only (max 32 UTF-8 bytes). */
	UFUNCTION(BlueprintCallable, Category = "RIXE|EOS")
	void LoginAnonymous(const FString& DisplayName);

	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	ERixeEOSLoginState GetLoginState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	bool IsLoggedIn() const { return State == ERixeEOSLoginState::LoggedIn; }

	/** Full EOS product user id (empty until logged in). Not secret, but do not display it publicly. */
	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	FString GetProductUserId() const { return ProductUserId; }

	/** Last error, readable by players (French UI text is built in Blueprints). */
	UFUNCTION(BlueprintPure, Category = "RIXE|EOS")
	FString GetLastError() const { return LastError; }

	UPROPERTY(BlueprintAssignable, Category = "RIXE|EOS")
	FRixeEOSLoginComplete OnLoginComplete;

	/** EOS Connect ID token (JWT) of the local user, empty when not logged in. Sent to the host to prove the product user id. */
	FString CopyIdToken() const;

	/**
	 * Host side: asks EOS to verify that Jwt is a valid ID token for ExpectedId. Done(true) runs on the game thread
	 * once EOS confirms. Returns false (Done never called) when EOS is unavailable or the input is malformed.
	 */
	bool VerifyIdToken(const FString& ExpectedId, const FString& Jwt, TFunction<void(bool)> Done) const;

	/** Internal: EOS callbacks (static C trampolines) forward here. */
	void HandleCreateDeviceId(int32 ResultCode);
	void HandleConnectLogin(int32 ResultCode, void* LocalUserId, void* ContinuanceToken);
	void HandleCreateUser(int32 ResultCode, void* LocalUserId);

private:
	void* GetConnectHandle() const;
	void ConnectLogin();
	void Finish(bool bSuccess, const FString& Message);
	static FString Redact(const FString& Id);

	ERixeEOSLoginState State = ERixeEOSLoginState::NotLoggedIn;
	FString ProductUserId;
	FString LastError;
	FString PendingDisplayName;
	bool bAutoLoginScheduled = false;
};
