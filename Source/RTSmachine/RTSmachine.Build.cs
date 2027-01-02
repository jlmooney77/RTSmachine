using UnrealBuildTool;
public class RTSmachine : ModuleRules
{
    public RTSmachine(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "RTSCoreRuntime"
        });
        if (target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "MeshDescription", "StaticMeshDescription", "AssetRegistry" });
        if (target.Type == TargetType.Game && target.Configuration == UnrealTargetConfiguration.Development)
        {
            foreach (string example in new[] { "IndustrialExpansion", "HoldTheLine", "OperationNorthernPass", "FinalStand", "ReliefColumn", "AlliedRelief", "SignalGate", "GateRun", "SupplyLine", "Construct", "CancelBuild", "Factory", "Produce", "BlockedExit", "Health", "FactoryLoss", "Combat", "CeaseFire", "Victory", "Draw", "Opening", "Reference", "Delivery", "Unload", "Harvest", "MovementTest", "PreciseMove", "SnapshotTest", "Square", "TickTrace", "BorderClash", "ArmsRace", "FieldTrials", "AbilityTrials", "StatusTrials", "TreatyTrials", "ScoutWatch", "SilentWatch", "RidgeControl", "TwinWells", "SkyPass", "StormFront", "LinePass", "WedgePass", "GuardPost", "RiverPatrol", "FirstStrike", "TwinSpear", "FortressDuel", "LastForce", "RidgeCrown", "SummitOpening", "Effects", "FieldOrders", "RuleTrial", "PlannerTrial", "CartRoute", "GuardLine", "RollCart", "TIFPatrol" })
                RuntimeDependencies.Add("$(ProjectDir)/Scripts/" + example + ".rts", StagedFileType.NonUFS);
        }
    }
}
