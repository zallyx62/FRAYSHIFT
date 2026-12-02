using UnrealBuildTool;

public class fps : ModuleRules
{
	public fps(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });

		// EOS: the platform handle comes from OnlineSubsystemEOS; the SDK headers from EOSSDK/EOSShared.
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CoreOnline",
			"OnlineSubsystem",
			"OnlineSubsystemUtils",
			"OnlineSubsystemEOS",
			"EOSShared",
			"EOSSDK",
			"Sockets",
			"EngineSettings",
			"ApplicationCore", // clipboard for /code copy
		});
	}
}
