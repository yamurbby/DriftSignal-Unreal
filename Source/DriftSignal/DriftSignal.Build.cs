// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class DriftSignal : ModuleRules
{
	public DriftSignal(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"ChaosVehicles",
			"PhysicsCore",
			"UMG",
			"Slate"
		});

		PublicIncludePaths.AddRange(new string[] {
			"DriftSignal",
			"DriftSignal/SportsCar",
			"DriftSignal/OffroadCar",
			"DriftSignal/Variant_OffRoad",
			"DriftSignal/Variant_TimeTrial",
			"DriftSignal/Variant_TimeTrial/UI"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "RenderCore", "SlateCore" });

		string GitHash = "unknown";
		try
		{
			string ProjectDir = System.IO.Path.GetFullPath(System.IO.Path.Combine(ModuleDirectory, "..", ".."));
			System.Diagnostics.ProcessStartInfo StartInfo = new System.Diagnostics.ProcessStartInfo
			{
				FileName = "git",
				Arguments = "rev-parse --short=7 HEAD",
				WorkingDirectory = ProjectDir,
				RedirectStandardOutput = true,
				UseShellExecute = false,
				CreateNoWindow = true
			};
			using (System.Diagnostics.Process Git = System.Diagnostics.Process.Start(StartInfo))
			{
				if (Git != null)
				{
					string Output = Git.StandardOutput.ReadToEnd().Trim();
					Git.WaitForExit(5000);
					bool bHash = Git.ExitCode == 0 && Output.Length >= 7 && Output.Length <= 12;
					for (int Index = 0; bHash && Index < Output.Length; ++Index)
					{
						char Char = Output[Index];
						bHash = (Char >= '0' && Char <= '9') || (Char >= 'a' && Char <= 'f');
					}
					if (bHash)
					{
						GitHash = Output;
					}
				}
			}
		}
		catch
		{
		}
		PublicDefinitions.Add("DS_GIT_HASH=\"" + GitHash + "\"");

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
