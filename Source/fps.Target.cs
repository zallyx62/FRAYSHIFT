// RIXE game target (phase 3: C++ module for EOS anonymous login, owner decision 1 Dec 2026).
using UnrealBuildTool;

public class fpsTarget : TargetRules
{
	public fpsTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("fps");
	}
}
