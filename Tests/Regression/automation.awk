# Require a complete, nonempty run even if the editor exits successfully.
# Keep the established tests as a baseline. Additional RTS.* tests run automatically.
BEGIN {
    split("AIFramework Abilities Animation Briefing Camera Campaign CampaignAuthoring Capabilities ClientView Combat CommandHistory Construction ContentValidation Delivery Diagnostics Dialogue Diplomacy Economy EditorTools EntityCatalog Factions Formations GameDefinitions GameModes Gamepad Harvest Health Intelligence LargeScale Lifecycle Lobby Mission MissionActions MissionAuthoring MissionIntegration MissionObjectives MissionOutcomes MissionRegions MissionRoster MissionState MissionTriggers MissionView Movement Navigation Outcome PlayerSessions Presentation Production Reconnection Reference ReplayViewer Research RuntimeContract SaveLoad Scripts Selection Serialization SharedPlayback Snapshots Spatial StatusEffects StrategicAI StrategyAuthoring StrategyBrowser StrategyIntegration Territory Themes Upgrades Visibility Visuals Worlds Terrain Effects Audio FrontEnd CommandHUD TacticalMap Settings MultiplayerUI Authoring ReferenceContent GameManifests Registries Systems ResourceCatalogs Composition Orders Conditions Scenarios CatalogAI DynamicInterfaces Extensions IndependentPackages ReferenceGames", names)
    for (i in names) required["RTS.Foundation." names[i]]=1
}
/Found [0-9]+ automation tests based on/ {
    match($0, /Found [0-9]+/)
    expected=substr($0,RSTART+6,RLENGTH-6)+0
}
/Test Completed[.] Result=/ {
    if (!/Result=\{Success\}/) bad=1
    path=$0
    sub(/^.*Path=\{/, "", path)
    sub(/\}.*/, "", path)
    if (path !~ /^RTS\./ || seen[path]++) bad=1
    delete required[path]
    count++
}
END {
    for (name in required) { print "Missing test", name; bad=1 }
    print "Completed", count+0, "of", expected+0, "Unreal tests"
    if (bad || !expected || count!=expected) exit 1
}
