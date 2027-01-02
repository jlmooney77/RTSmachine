"""Regression orchestration. Paths are relative to the repository root."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

import desktop
import production
from processes import execute

BASE = Path("Tests/Regression")
REQUIRED = {
    "quick": ["abilities", "actions", "authoring", "automation", "briefing", "campaign", "campaign-authoring", "campaign-integration", "capabilities", "carryover", "cinematic-runtime", "cinematics", "combat", "construction", "decisions", "delivery", "dialogue", "diplomacy", "economy", "factions", "gamepad", "harvest", "health", "integration", "mission", "mission-outcomes", "mission-view", "objectives", "outcome", "persistence", "precise-move", "production", "progression", "reference", "regions", "research", "roster", "sequencer", "state", "status-effects", "triggers", "upgrades", "visibility", "intelligence", "territory", "navigation", "formations", "game-definitions", "entity-catalog", "animation", "worlds", "terrain", "effects", "audio", "front-end", "themes", "ai-framework", "strategic-ai", "game-modes", "strategy-ui", "strategy-integration", "runtime", "save-load", "history", "replay"],
    "full": ["abilities", "actions", "briefing", "campaign", "campaign-authoring", "campaign-integration", "cinematic-runtime", "cinematics", "decisions", "decisions-dedicated", "dialogue", "diplomacy", "display", "factions", "lobby", "mission", "mission-outcomes", "mission-view", "movement", "multiplayer", "outcome", "reconnection", "reference", "research", "roster", "rendered-client", "selection", "sequencer", "sessions", "shared-playback", "shared-playback-dedicated", "shared-playback-disconnect", "shared-playback-interrupt", "snapshots", "state", "status-effects", "transitions", "transitions-dedicated", "upgrades", "visibility", "intelligence", "territory", "navigation", "formations", "game-definitions", "worlds", "terrain", "effects", "audio", "hud", "authoring", "reference-content", "multiplayer-ui", "settings", "tactical-map", "tactical-sight", "effects-render", "terrain-render", "ai-framework", "strategic-ai", "game-modes", "strategy-ui", "strategy-integration"],
}
FACTION_ASSETS = ["Content/Strategies/LinePass.uasset", "Content/Strategies/WedgePass.uasset",
                  "Content/Strategies/SkyPass.uasset", "Content/Strategies/StormFront.uasset",
                  "Content/Strategies/RidgeControl.uasset", "Content/Strategies/TwinWells.uasset",
                  "Content/Strategies/SilentWatch.uasset", "Content/Strategies/FieldReports.uasset",
                  "Content/Strategies/ScoutWatch.uasset", "Content/Strategies/HighPass.uasset",
                  "Content/Strategies/BorderTruce.uasset", "Content/Strategies/TreatyTrials.uasset",
                  "Content/Factions/Reference.uasset", "Content/Factions/Fey.uasset",
                  "Content/Factions/Alchemists.uasset", "Content/Strategies/StatusTrials.uasset",
                  "Content/StatusEffects/Venom.uasset", "Content/StatusEffects/Chill.uasset",
                  "Content/StatusEffects/Sanctuary.uasset", "Content/Abilities/VenomDart.uasset",
                  "Content/Abilities/FrostBolt.uasset", "Content/Abilities/Safeguard.uasset",
                  "Content/Abilities/Purify.uasset",
                  "Content/Factions/Wardens.uasset", "Content/Strategies/AbilityTrials.uasset",
                  "Content/Abilities/ArcShot.uasset", "Content/Abilities/Mend.uasset", "Content/Abilities/SecondWind.uasset",
                  "Content/Factions/Vanguard.uasset", "Content/Strategies/FieldTrials.uasset",
                  "Content/Technologies/Tempering.uasset", "Content/Technologies/Drill.uasset",
                  "Content/Upgrades/SteelKit.uasset", "Content/Upgrades/FieldTraining.uasset",
                  "Content/Factions/Academy.uasset", "Content/Strategies/ArmsRace.uasset",
                  "Content/Technologies/Metallurgy.uasset", "Content/Technologies/Armaments.uasset",
                  "Content/Factions/Infernal.uasset", "Content/Strategies/BorderClash.uasset"]
MODE_ASSETS = FACTION_ASSETS + ["Content/GameModes/" + name + ".uasset"
    for name in ("Stronghold", "Elimination", "KingOfTheHill")] + ["Content/Strategies/" + name + ".uasset"
    for name in ("FortressDuel", "LastForce", "RidgeCrown")]
BROWSER_ASSETS = MODE_ASSETS + ["Content/Strategies/BastionWatch.uasset",
    "Content/Strategies/CrownCrossing.uasset", "Content/AI/Sentinel.uasset"]
INTEGRATION_ASSETS = MODE_ASSETS + ["Content/AI/Marshal.uasset", "Content/Strategies/SummitRush.uasset",
    "Content/Strategies/SummitSiege.uasset"]
GAME_ASSETS = BROWSER_ASSETS + ["Content/Games/IronFront.uasset", "Content/Games/NorthernExpedition.uasset",
                               "Content/Campaigns/NorthernFront.uasset", "Content/Missions/IndustrialExpansion.uasset"]
THEME_ASSETS = ["Content/AssetLibraries/BasicForms.uasset"] + [
    f"Content/{folder}/{name}{suffix}.uasset" for name in ("Glacier", "Ember")
    for folder, suffix in (("Themes", ""), ("Games", "Demo"))]
CATALOG_ASSETS = ["Content/Entities/" + name + ".uasset" for name in
                  ("AssemblyBay", "Surveyor", "Fabricator", "OreSeam", "TransferHub")] + [
    "Content/Animations/ScoutMotion.uasset", "Content/Animations/FactoryMotion.uasset",
    "Content/Games/FoundryLab.uasset", "Content/EntityCatalogs/Workshop.uasset"]
WORLD_ASSETS = CATALOG_ASSETS + THEME_ASSETS + [
    "Content/Games/AtlasLab.uasset", "Content/Worlds/RelayWorld.uasset", "Content/Levels/RelayDeck.umap",
    "Content/MapDefinitions/CrossDeck.uasset", "Content/MapDefinitions/LongDeck.uasset"]
TERRAIN_ASSETS = WORLD_ASSETS + [
    "Content/Games/TerrainLab.uasset", "Content/MapDefinitions/Ridge.uasset", "Content/MapDefinitions/Pass.uasset",
    "Content/Terrains/HighRidge.uasset", "Content/Terrains/OpenPass.uasset"]
EFFECT_ASSETS = TERRAIN_ASSETS + ["Content/Games/EffectsLab.uasset"] + [
    f"Content/Effects/{name}.uasset" for name in ("Flash", "Sparks", "Recovery", "Assembly")]
AUDIO_ASSETS = EFFECT_ASSETS + ["Content/Games/AudioLab.uasset"] + [
    path for name in ("Discharge", "Ricochet", "Restore", "Latch")
    for path in (f"Content/Audio/Clips/{name}.uasset", f"Content/AudioDefinitions/{name}Audio.uasset")]
FRONT_END_ASSETS = AUDIO_ASSETS + GAME_ASSETS + [
    "Content/FrontEnds/Library.uasset", "Content/FrontEnds/Showcase.uasset"]
HUD_ASSETS = ["Content/HUDs/FieldOrders.uasset", "Content/HUDs/CompactOrders.uasset",
              "Content/Games/CommandLab.uasset", "Content/Games/CompactLab.uasset",
              "Content/Missions/IndustrialExpansion.uasset", "Content/Missions/HoldTheLine.uasset",
              "Content/Missions/OperationNorthernPass.uasset"]
TACTICAL_ASSETS = HUD_ASSETS + TERRAIN_ASSETS + [
    "Content/TacticalMaps/SectorMap.uasset", "Content/TacticalMaps/SurveyMap.uasset",
    "Content/Games/TacticalLab.uasset", "Content/Games/SurveyLab.uasset"]
SETTINGS_ASSETS = ["Content/Settings/Standard.uasset", "Content/Settings/Comfort.uasset"]
ROOM_ASSETS = ["Content/Multiplayer/Arena.uasset", "Content/Multiplayer/Crossing.uasset",
               "Content/Factions/Reference.uasset", "Content/FrontEnds/Library.uasset"]
PREVIEW_ASSETS = ["Content/Editor/Previews/PatrolWide.uasset", "Content/Editor/Previews/RidgeContrast.uasset",
                  "Content/Terrains/HighRidge.uasset", "Content/Themes/Glacier.uasset",
                  "Content/Animations/ScoutMotion.uasset", "Content/Effects/Sparks.uasset",
                  "Content/AudioDefinitions/LatchAudio.uasset", "Content/FrontEnds/Showcase.uasset"]
MANIFEST_ASSETS = [f"Content/Manifests/{name}.uasset" for name in ("ReferenceCore", "ReferencePair", "StrategyKit",
                                                               "NorthPack", "SouthPack", "AllianceKit",
                                                               "QuietWorkshop", "ManualDefense", "BasicBattle")]
SCENARIO_ASSETS = WORLD_ASSETS + ["Content/Games/ScenarioLab.uasset", "Content/Manifests/ScenarioKit.uasset"] + [
    f"Content/Missions/{name}.uasset" for name in ("SupplyLine", "RushOrder", "SplitOrders")]
REFERENCE_GAME_ASSETS = ["Content/" + path + ".uasset" for path in (
    "Entities/Cart", "Entities/Press", "EntityCatalogs/SoloRoute", "EntityCatalogs/AssemblyShift",
    "Games/Courier", "Games/Intercept", "Games/RollingMill", "Manifests/CourierKit",
    "Manifests/InterceptKit", "Manifests/MillKit")]
EXTENSION_ASSETS = ["Content/EntityCatalogs/ExchangeDesk.uasset", "Content/Games/ExtensionLab.uasset",
                    "Content/Manifests/ExtensionKit.uasset"]
INTERFACE_ASSETS = ["Content/HUDs/Ledger.uasset", "Content/Games/InterfaceLab.uasset",
                    "Content/Manifests/InterfaceKit.uasset"]
AI_ASSETS = ["Content/AI/Prospector.uasset", "Content/AI/DeckPatrol.uasset", "Content/Missions/TwinBases.uasset",
             "Content/Capabilities/CrystalPocket.uasset", "Content/Entities/CrystalSeam.uasset",
             "Content/EntityCatalogs/CrystalFleet.uasset", "Content/Games/PlannerLab.uasset",
             "Content/Manifests/PlannerKit.uasset", "Scripts/PlannerTrial.rts"]
RULE_ASSETS = ["Content/Games/RuleLab.uasset", "Content/Manifests/RuleKit.uasset",
               "Content/EntityCatalogs/TrialRules.uasset", "Scripts/RuleTrial.rts"]
ORDER_ASSETS = ["Content/Games/OrderLab.uasset", "Content/Manifests/OrderKit.uasset",
                "Content/EntityCatalogs/FieldOrders.uasset", "Scripts/FieldOrders.rts"]
COMPOSITION_ASSETS = ["Content/Games/AssemblyLab.uasset", "Content/Manifests/AssemblyKit.uasset",
                      "Content/EntityCatalogs/ComposedFleet.uasset"]
COMPOSITION_ASSETS += [f"Content/Entities/{name}.uasset" for name in
                       ("FieldRig", "RelayForge", "AlloyVein", "FieldDock")]
COMPOSITION_ASSETS += [f"Content/Capabilities/{name}.uasset" for name in
                       ("Treads", "Extractor", "ToolArm", "PulseGun", "AssemblyLine",
                        "OrePocket", "ReceivingDock", "FoundationPad")]
MARKET_ASSETS = ["Content/Games/Markets.uasset", "Content/Manifests/ExchangeKit.uasset",
                 "Content/Campaigns/ReserveRoute.uasset"] + [
                     f"Content/EntityCatalogs/Market{n}.uasset" for n in (1, 2, 6, 15)]
REFERENCE_FIELD = ["Content/FrontEnds/ReferenceField.uasset", "Content/Games/PolarField.uasset",
                   "Content/Games/CinderField.uasset"]
FIXTURES = {
    "full-reference-content": REFERENCE_FIELD + AUDIO_ASSETS + TACTICAL_ASSETS + ["Scripts/Effects.rts"],
    "full-authoring": PREVIEW_ASSETS + ROOM_ASSETS + SETTINGS_ASSETS + TACTICAL_ASSETS,
    "full-multiplayer-ui": ROOM_ASSETS,
    "full-settings": SETTINGS_ASSETS + TACTICAL_ASSETS,
    "full-tactical-map": TACTICAL_ASSETS,
    "full-tactical-sight": TACTICAL_ASSETS,
    "full-hud": HUD_ASSETS,
    "quick-front-end": FRONT_END_ASSETS,
    "quick-audio": AUDIO_ASSETS + ["Scripts/Effects.rts", "Scripts/Assembly.rts", "Scripts/Audio.rts",
                                   "Tests/Regression/audio-spatial.sh"],
    "full-audio": AUDIO_ASSETS + ["Tests/Regression/full/effects.sh"],
    "quick-effects": EFFECT_ASSETS,
    "full-effects": EFFECT_ASSETS,
    "full-effects-render": EFFECT_ASSETS + ["Scripts/Effects.rts", "Scripts/Assembly.rts"],
    "quick-terrain": TERRAIN_ASSETS,
    "full-terrain": TERRAIN_ASSETS,
    "full-terrain-render": TERRAIN_ASSETS + ["Tests/Regression/quick/terrain.sh"],
    "quick-worlds": WORLD_ASSETS,
    "full-worlds": WORLD_ASSETS,
    "quick-animation": CATALOG_ASSETS + THEME_ASSETS,
    "quick-entity-catalog": CATALOG_ASSETS + THEME_ASSETS,
    "quick-themes": BROWSER_ASSETS + THEME_ASSETS,
    "quick-game-definitions": GAME_ASSETS + MANIFEST_ASSETS,
    "quick-markets": MARKET_ASSETS + CATALOG_ASSETS + ["Scripts/FinalStand.rts", BASE / "market-balances.sh"],
    "full-markets": MARKET_ASSETS + CATALOG_ASSETS + [BASE / "market-balances.sh"],
    "quick-systems": MANIFEST_ASSETS + GAME_ASSETS + EFFECT_ASSETS,
    "full-registries": GAME_ASSETS + MANIFEST_ASSETS + REFERENCE_FIELD,
    "full-game-definitions": GAME_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-save-load": INTEGRATION_ASSETS,
    "quick-strategy-integration": INTEGRATION_ASSETS + ["Scripts/SummitOpening.rts"],
    "full-strategy-integration": INTEGRATION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-strategy-ui": BROWSER_ASSETS,
    "full-strategy-ui": BROWSER_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-game-modes": MODE_ASSETS + ["Scripts/FortressDuel.rts", "Scripts/LastForce.rts", "Scripts/RidgeCrown.rts"],
    "full-game-modes": MODE_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-strategic-ai": FACTION_ASSETS + ["Content/AI/Raider.uasset", "Content/AI/Marshal.uasset",
        "Content/Strategies/FirstStrike.uasset", "Content/Strategies/TwinSpear.uasset",
        "Scripts/FirstStrike.rts", "Scripts/TwinSpear.rts"],
    "full-strategic-ai": FACTION_ASSETS + ["Content/AI/Marshal.uasset", "Content/Strategies/TwinSpear.uasset",
        "Tests/Regression/full/factions.sh"],
    "quick-ai-framework": FACTION_ASSETS + ["Content/AI/Sentinel.uasset", "Content/AI/Outrider.uasset",
        "Content/Strategies/GuardPost.uasset", "Content/Strategies/RiverPatrol.uasset",
        "Scripts/GuardPost.rts", "Scripts/RiverPatrol.rts"],
    "full-ai-framework": FACTION_ASSETS + ["Content/AI/Sentinel.uasset", "Content/Strategies/GuardPost.uasset",
        "Tests/Regression/full/factions.sh"],
    "quick-formations": FACTION_ASSETS + ["Scripts/LinePass.rts", "Scripts/WedgePass.rts"],
    "full-formations": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-navigation": FACTION_ASSETS + ["Scripts/SkyPass.rts", "Scripts/StormFront.rts"],
    "full-navigation": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-territory": FACTION_ASSETS + ["Scripts/RidgeControl.rts", "Scripts/TwinWells.rts"],
    "full-territory": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-intelligence": FACTION_ASSETS + ["Scripts/SilentWatch.rts"],
    "full-reconnection": FACTION_ASSETS + ["Tests/Regression/full/sessions.sh", "Content/Missions/TwinBases.uasset"],
    "full-lobby": FACTION_ASSETS,
    "full-intelligence": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-visibility": FACTION_ASSETS + ["Scripts/ScoutWatch.rts"],
    "full-visibility": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-diplomacy": FACTION_ASSETS + ["Scripts/TreatyTrials.rts"],
    "full-diplomacy": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-status-effects": FACTION_ASSETS + ["Scripts/StatusTrials.rts"],
    "full-status-effects": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-abilities": FACTION_ASSETS + ["Scripts/AbilityTrials.rts"],
    "full-abilities": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-upgrades": FACTION_ASSETS + ["Scripts/FieldTrials.rts"],
    "full-upgrades": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "quick-research": FACTION_ASSETS + ["Scripts/ArmsRace.rts"],
    "quick-factions": FACTION_ASSETS + ["Scripts/BorderClash.rts"],
    "full-research": FACTION_ASSETS + ["Tests/Regression/full/factions.sh"],
    "full-factions": FACTION_ASSETS,
    "quick-campaign-integration": ["Tests/Regression/packaged.py", "Content/Campaigns/PassageOfDawn.uasset",
                                   "Scripts/FinalStand.rts", "Content/Missions/IndustrialExpansion.uasset",
                                   "Content/Missions/HoldTheLine.uasset", "Content/Missions/FinalStand.uasset"],
    "full-campaign-integration": ["Tests/Regression/packaged.py", "Content/Campaigns/SignalChain.uasset",
                                  "Content/Cinematics/Approach.uasset", "Content/Missions/LastScout.uasset",
                                  "Content/Missions/CrossingGuard.uasset", "Content/Missions/RidgeGuard.uasset"],
    **{name: ["Content/Campaigns/JointWatch.uasset", "Content/Campaigns/SharedApproach.uasset",
              "Content/Missions/LastScout.uasset", "Content/Missions/CrossingGuard.uasset",
              "Content/Missions/RidgeGuard.uasset", "Content/Cinematics/Approach.uasset",
              "Tests/Regression/full/shared-playback.sh"]
       for name in ("full-shared-playback", "full-shared-playback-dedicated", "full-shared-playback-disconnect", "full-shared-playback-interrupt")},
    "performance": ["Tests/Regression/performance.py"],
    "quick-decisions": ["Content/Campaigns/Crossroads.uasset", "Scripts/FinalStand.rts",
                        "Content/Missions/FinalStand.uasset", "Content/Missions/IndustrialExpansion.uasset",
                        "Content/Missions/HoldTheLine.uasset"],
    **{name: ["Tests/Regression/full/transitions.sh", "Content/Campaigns/ScoutCouncil.uasset",
              "Content/Missions/LastScout.uasset", "Content/Missions/CrossingGuard.uasset",
              "Content/Missions/RidgeGuard.uasset"]
       for name in ("full-decisions", "full-decisions-dedicated")},
    "quick-briefing": ["Content/Campaigns/FrontierOrders.uasset", "Scripts/FinalStand.rts",
                       "Content/Missions/FinalStand.uasset", "Content/Missions/IndustrialExpansion.uasset",
                       "Content/Missions/HoldTheLine.uasset"],
    "full-briefing": ["Tests/Regression/full/mission-outcomes.sh", "Content/Campaigns/ScoutOrders.uasset",
                      "Content/Missions/LastScout.uasset"],
    "quick-dialogue": ["Content/Campaigns/CheckpointRadio.uasset", "Content/Cinematics/Approach.uasset",
                       "Content/Missions/FinalStand.uasset", "Content/Missions/IndustrialExpansion.uasset",
                       "Scripts/FinalStand.rts"],
    "full-dialogue": ["Tests/Regression/full/mission-outcomes.sh", "Content/Campaigns/SilentRelay.uasset",
                      "Content/Missions/LastScout.uasset", "Content/Missions/CrossingGuard.uasset"],
    "quick-sequencer": ["Content/Campaigns/HighApproach.uasset", "Content/Campaigns/SafeLanding.uasset",
                        "Content/Cinematics/Approach.uasset", "Content/Missions/FinalStand.uasset"],
    "full-sequencer": ["Tests/Regression/full/mission-outcomes.sh", "Content/Campaigns/RelayApproach.uasset",
                       "Content/Cinematics/Approach.uasset", "Content/Missions/LastScout.uasset"],
    "quick-cinematic-runtime": ["Content/Campaigns/SignalHeights.uasset", "Content/Campaigns/TwinVigil.uasset",
                                "Scripts/FinalStand.rts", "Content/Missions/IndustrialExpansion.uasset"],
    "full-cinematic-runtime": ["Tests/Regression/full/mission-outcomes.sh", "Content/Campaigns/TwinVigil.uasset",
                               "Content/Missions/LastScout.uasset", "Content/Missions/CrossingGuard.uasset"],
    "full-cinematics": ["Tests/Regression/full/mission-outcomes.sh", "Content/Campaigns/CrossingWatch.uasset",
                        "Content/Missions/LastScout.uasset", "Content/Missions/CrossingGuard.uasset"],
    "quick-cinematics": ["Content/Campaigns/Ridgeline.uasset", "Content/Campaigns/CrossingWatch.uasset",
                         "Scripts/FinalStand.rts"],
    "quick-carryover": ["Content/Campaigns/SupplyConvoy.uasset", "Content/Missions/IndustrialExpansion.uasset",
                        "Content/Missions/FinalStand.uasset", "Scripts/FinalStand.rts"],
    **{name: ["Content/Campaigns/BorderRelay.uasset", "Content/Missions/CrossingGuard.uasset",
              "Content/Missions/LastScout.uasset", "Tests/Regression/full/transitions.sh"]
       for name in ("full-transitions", "full-transitions-dedicated")},
    "quick-persistence": ["Content/Campaigns/CheckpointTrail.uasset", "Content/Campaigns/ReliefWatch.uasset"],
    "quick-progression": ["Content/Campaigns/ForkedPass.uasset", "Content/Campaigns/FactoryRelief.uasset",
                          "Scripts/FinalStand.rts"],
    "quick-campaign": [f"Content/Campaigns/{name}.uasset" for name in
                       ("NorthernFront", "TrainingCampaign", "BorderCommand")] +
                      ["Scripts/IndustrialExpansion.rts", "Scripts/FinalStand.rts"],
    "quick-campaign-authoring": ["Content/Campaigns/ConvoyRoad.uasset", "Scripts/FinalStand.rts",
                                 "Content/Missions/FinalStand.uasset", "Content/Missions/IndustrialExpansion.uasset",
                                 "Content/Missions/HoldTheLine.uasset"],
    "full-campaign-authoring": ["Tests/Regression/full/mission-outcomes.sh", "Content/Campaigns/RiverPatrol.uasset",
                                "Content/Missions/LastScout.uasset", "Content/Missions/CrossingGuard.uasset"],
    "full-campaign": ["Tests/Regression/full/mission-outcomes.sh",
                      "Content/Campaigns/BorderCommand.uasset", "Content/Missions/LastScout.uasset"],
    "quick-gamepad": [f"Content/Missions/{name}.uasset" for name in
                      ("IndustrialExpansion", "HoldTheLine", "OperationNorthernPass")],
    "quick-automation": REFERENCE_GAME_ASSETS + EXTENSION_ASSETS + INTERFACE_ASSETS + AI_ASSETS + SCENARIO_ASSETS + RULE_ASSETS + ORDER_ASSETS + COMPOSITION_ASSETS + MARKET_ASSETS + MANIFEST_ASSETS + REFERENCE_FIELD + PREVIEW_ASSETS + ROOM_ASSETS + SETTINGS_ASSETS + TACTICAL_ASSETS + FRONT_END_ASSETS + INTEGRATION_ASSETS + ["Tests/Regression/automation.awk", "Content/Campaigns/ConvoyRoad.uasset",
                         "Content/Campaigns/RiverPatrol.uasset"],
    "quick-mission-outcomes": ["Content/Missions/FinalStand.uasset", "Scripts/FinalStand.rts"],
    "full-mission-outcomes": ["Content/Missions/LastScout.uasset"],
    "quick-mission-view": ["Content/Missions/Waypoints.uasset", "Scripts/SupplyLine.rts"],
    "full-mission-view": ["Content/Missions/SplitOrders.uasset"],
    "quick-authoring": ["Content/Missions/FoundryLesson.uasset", "Content/Missions/FoundryRush.uasset"],
    "quick-integration": [path for name in ("IndustrialExpansion", "HoldTheLine", "OperationNorthernPass")
                          for path in (f"Content/Missions/{name}.uasset", f"Scripts/{name}.rts")],
    "quick-actions": ["Content/Missions/ReliefColumn.uasset", "Content/Missions/BlockedPass.uasset", "Scripts/ReliefColumn.rts"],
    "full-actions": ["Content/Missions/AlliedRelief.uasset", "Scripts/AlliedRelief.rts"],
    "quick-triggers": ["Content/Missions/SignalGate.uasset", "Content/Missions/PulseChain.uasset", "Scripts/SignalGate.rts"],
    "quick-regions": ["Content/Missions/GateRun.uasset", "Content/Missions/HighPass.uasset", "Scripts/GateRun.rts"],
    "quick-objectives": ["Content/Missions/SupplyLine.uasset", "Content/Missions/RushOrder.uasset", "Scripts/SupplyLine.rts"],
    "quick-state": ["Content/Missions/WatchPost.uasset"],
    "full-state": ["Content/Missions/SignalRelay.uasset"],
    "quick-roster": ["Content/Missions/Frontier.uasset"],
    "full-roster": ["Content/Missions/TwinBases.uasset", "Tests/Regression/full/reference.sh"],
    "quick-mission": ["Content/Missions/FieldSurvey.uasset", "Content/Missions/BorderPatrol.uasset"],
    "quick-reference": ["Scripts/Opening.rts", "Scripts/Reference.rts"],
    "quick-outcome": ["Scripts/Victory.rts", "Scripts/Draw.rts"],
    "quick-combat": ["Scripts/Combat.rts", "Scripts/CeaseFire.rts"],
    "quick-construction": ["Scripts/Construct.rts", "Scripts/CancelBuild.rts", "Scripts/Factory.rts"],
    "quick-production": ["Scripts/Produce.rts", "Scripts/BlockedExit.rts"],
    "quick-delivery": ["Scripts/Delivery.rts", "Scripts/Unload.rts"],
    "quick-health": ["Scripts/Health.rts", "Scripts/FactoryLoss.rts"],
    "quick-harvest": ["Scripts/Harvest.rts"],
    "quick-precise-move": ["Scripts/PreciseMove.rts"],
    "full-snapshots": ["Tests/snapshots.sh", "Scripts/SnapshotTest.rts"],
    "full-multiplayer": ["Tests/multiplayer.sh"],
    "full-rendered-client": ["Tests/multiplayer.sh"],
}


def plan(args):
    if args.suite in ("fey-design", "fey"):
        stages = {"design-tests": BASE / "test_fey_design.py", "design": BASE / "fey_design.py",
                "boundaries": BASE / "architecture.py"}
        if args.suite == "fey":
            stages.update({"framework": None, "fey-tests": BASE / "test_fey_project.py",
                           "build": None, "content": BASE / "content.sh",
                           "quick-automation": BASE / "quick/automation.sh",
                           "fey-editor": BASE / "fey_project.py"})
            if desktop.HOST == "Windows":
                stages["fey-packages"] = BASE / "fey_project.py"
        return stages
    if args.suite == "reference-games":
        stages = {"framework": None}
        if not args.skip_build:
            stages["build"] = None
            stages["package-build"] = Path("package.sh")
        stages["independent-packages"] = BASE / "independent.py"
        stages["reference-games"] = BASE / "reference_games.py"
        return stages
    if args.suite in ("integration", "architecture", "phase9"):
        stages = {"portable": None, "framework": None}
        if args.suite in ("architecture", "phase9"):
            if args.suite == "phase9":
                stages["scale"] = BASE / "movement.sh"
            stages["boundaries"] = BASE / "architecture.py"
        if not args.skip_build:
            stages["build"] = None
        stages["content"] = BASE / "content.sh"
        stages["quick-automation"] = BASE / "quick/automation.sh"
        if args.suite in ("architecture", "phase9"):
            stages["modules"] = BASE / "modules.sh"
            stages["continuity"] = BASE / "continuity.sh"
            stages["full-mission-view"] = BASE / "full/mission-view.sh"
            stages["quick-systems"] = BASE / "quick/systems.sh"
            stages["full-registries"] = BASE / "full/registries.sh"
            stages["quick-markets"] = BASE / "quick/markets.sh"
            stages["full-markets"] = BASE / "full/markets.sh"
        if not args.skip_build:
            stages["package-build"] = Path("package.sh")
        if args.suite in ("architecture", "phase9") and desktop.HOST == "Windows" and not args.skip_build:
            stages["independent-packages"] = BASE / "independent.py"
            stages["reference-games"] = BASE / "reference_games.py"
        stages["presentation-compare"] = BASE / "integration.py"
        if args.suite == "phase9":
            stages["phase9-evidence"] = BASE / "phase9.py"
        return stages
    if args.suite == "presentation":
        stages = {"portable": None, "framework": None}
        if not args.skip_build:
            stages["build"] = None
        stages["content"] = BASE / "content.sh"
        for name in ("automation", "runtime", "game-definitions", "entity-catalog", "animation", "worlds", "terrain", "effects", "audio", "front-end", "themes", "replay"):
            stages["quick-" + name] = BASE / "quick" / (name + ".sh")
        stages["full-game-definitions"] = BASE / "full/game-definitions.sh"
        stages["full-worlds"] = BASE / "full/worlds.sh"
        stages["full-terrain"] = BASE / "full/terrain.sh"
        stages["full-effects"] = BASE / "full/effects.sh"
        stages["full-audio"] = BASE / "full/audio.sh"
        stages["full-reference-content"] = BASE / "full/reference-content.sh"
        stages["full-authoring"] = BASE / "full/authoring.sh"
        stages["full-multiplayer-ui"] = BASE / "full/multiplayer-ui.sh"
        stages["full-settings"] = BASE / "full/settings.sh"
        stages["full-tactical-map"] = BASE / "full/tactical-map.sh"
        stages["full-tactical-sight"] = BASE / "full/tactical-sight.sh"
        stages["full-hud"] = BASE / "full/hud.sh"
        return stages
    if args.suite == "production":
        return {"portable": None, "framework": None, "build": None,
                "content": BASE / "content.sh", "quick-automation": BASE / "quick/automation.sh",
                "continuity": BASE / "continuity.sh", "full-game-definitions": BASE / "full/game-definitions.sh",
                "scale": BASE / "movement.sh", "audit": BASE / "production.py"}
    if args.suite == "scale":
        return {"portable": None, "framework": None, "scale": BASE / "movement.sh"}
    if args.suite == "selftest":
        return {"framework": None}
    if args.suite in ("dedicated", "dedicated-editor", "deployment"):
        stages = {"framework": None}
        if not args.skip_build:
            if args.suite in ("dedicated", "deployment"):
                stages["dedicated-build"] = Path("dedicated.cmd")
            else:
                stages["build"] = None
        stages[args.suite] = BASE / ("deployment.py" if args.suite == "deployment" else "dedicated.py")
        return stages
    if args.suite in ("lan-host", "lan-client"):
        return {args.suite: BASE / "packaged.py"}
    if args.suite == "package":
        stages = {"framework": None}
        if not args.skip_build:
            stages["package-build"] = Path("package.sh")
        stages["package-smoke"] = BASE / "packaged.py"
        return stages
    stages = {"portable": None}
    if args.suite != "portable":
        stages["framework"] = None
        if not args.skip_build:
            stages["build"] = None
        if args.suite == "performance":
            stages["performance"] = BASE / "performance.sh"
            return stages
        for group in (["quick", "full"] if args.suite == "full" else ["quick"]):
            folder = BASE / group
            paths = set(folder.glob("*.sh"))
            paths.update(folder / (name + ".sh") for name in REQUIRED[group])
            for path in sorted(paths):
                stages[group + "-" + path.stem] = path
    return stages


def options(argv):
    parser = argparse.ArgumentParser(prog="bash regression.sh")
    parser.add_argument("suite", nargs="?", default="quick",
                        choices=["fey", "fey-design", "phase9", "reference-games", "architecture", "integration", "presentation", "production", "scale", "portable", "selftest", "quick", "full", "performance", "package", "lan-host", "lan-client",
                                 "dedicated", "dedicated-editor", "deployment"])
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--skip-build", action="store_true")
    group.add_argument("--rebuild", action="store_true", help="Use UE Rebuild.bat")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--timeout", action="append", default=[], metavar="[STAGE=]SECONDS")
    args = parser.parse_args(argv)
    if args.suite == "reference-games" and desktop.HOST != "Windows":
        parser.error("Reference game package verification requires Win64")
    if args.suite == "fey" and args.skip_build:
        parser.error("fey requires current game assets and binaries")
    if args.suite == "phase9" and args.skip_build:
        parser.error("phase9 requires fresh editor and package builds")
    if args.suite == "production" and args.skip_build:
        parser.error("production requires an editor build")
    stages = plan(args)
    if args.rebuild and "build" not in stages:
        parser.error("--rebuild requires an editor build suite")
    default = None
    overrides = {}
    for value in args.timeout:
        name, sep, seconds = value.rpartition("=")
        if (sep and name not in stages) or not seconds.isdecimal() or not 1 <= int(seconds) <= 86400:
            parser.error("use an existing stage and 1..86400 seconds, e.g. --timeout build=1800")
        if sep:
            overrides[name] = int(seconds)
        else:
            default = int(seconds)
    defaults = {"fey-editor": 900, "fey-packages": 7200, "phase9-evidence": 900, "reference-games": 3600, "independent-packages": 3600, "full-markets": 600, "presentation-compare": 960, "scale": 900, "build": 1800, "package-build": 3600, "dedicated-build": 86400,
                "quick-campaign": 600, "quick-save-load": 600, "quick-persistence": 600, "deployment": 480, "dedicated": 720, "dedicated-editor": 480, "full-reconnection": 600, "full-sessions": 600, "package-smoke": 1200}
    limits = {name: overrides.get(name, default or defaults.get(name, 360)) for name in stages}
    return args, stages, limits


def prepare(name, path, args, env):
    bash = env["RTS_BASH"]
    env["RTS_RENDER_API"] = "-dx11" if desktop.HOST == "Windows" else ""
    files = list(FIXTURES.get(name, []))
    tools = []
    if name in ("dedicated", "deployment") and desktop.HOST != "Windows":
        raise ValueError("Native dedicated binaries require Windows. Use dedicated-editor.")
    if name in ("boundaries", "phase9-evidence", "design-tests", "design", "fey-tests"):
        files.append(path)
        command = [sys.executable, "-B", str(path)]
    elif name == "audit":
        files += [path, BASE / "scale.py"]
        command = [sys.executable, "-B", str(path)]
    elif name == "portable":
        tools = ["mkdir", env.get("CXX") or ("cl.exe" if shutil.which("cl.exe") else "c++")]
        files += ["check.sh", "Tests/authority.cpp", "Tests/model.cpp"]
        command = [bash, "check.sh"]
    elif name == "scale":
        files += [path, BASE / "scale.py", "Tests/scale.cpp"]
        tools = [env.get("CXX") or ("cl.exe" if shutil.which("cl.exe") else "c++")]
        env["RTS_PYTHON"] = Path(sys.executable).as_posix()
        command = [bash, path.as_posix(), "scale"]
    elif name in ("fey-editor", "fey-packages"):
        editor = desktop.editor(Path(env["UE_ROOT"]) / "Engine")
        project = Path("RTSmachine.uproject").resolve()
        files += [editor, project, path, "Packages/ThoseInfernalFey.json", "Scripts/TIFPatrol.rts"]
        env.update(RTS_EDITOR=editor.as_posix(), RTS_PROJECT=project.as_posix())
        command = [sys.executable, "-B", str(path), name.split("-")[1]]
    elif name == "independent-packages":
        files += [path, "Packages/Desk.json", "Packages/Field.json", "Scripts/FieldOrders.rts"]
        command = [sys.executable, "-B", str(path), "--skip-build", "Desk", "Field"]
    elif name == "reference-games":
        files += [path, BASE / "independent.py"]
        files += ["Packages/" + profile + ".json" for profile in ("Courier", "Intercept", "Mill", "Permit")]
        files += ["Scripts/" + script + ".rts" for script in ("CartRoute", "GuardLine", "RollCart", "RuleTrial")]
        command = [sys.executable, "-B", str(path)]
    elif name == "presentation-compare":
        if not env.get("UE_ROOT"):
            raise ValueError("Set UE_ROOT to the Unreal installation containing Engine")
        editor = desktop.editor(Path(env["UE_ROOT"]) / "Engine")
        project = Path("RTSmachine.uproject").resolve()
        files += [editor, project, path, BASE / "packaged.py", "Scripts/Effects.rts"] + EXTENSION_ASSETS + INTERFACE_ASSETS + AI_ASSETS + SCENARIO_ASSETS + RULE_ASSETS + ORDER_ASSETS + COMPOSITION_ASSETS + MARKET_ASSETS + MANIFEST_ASSETS + REFERENCE_FIELD + EFFECT_ASSETS
        env.update(RTS_EDITOR=editor.as_posix(), RTS_PROJECT=project.as_posix(),
                   RTS_ARCHITECTURE_PROBE="1" if args.suite in ("architecture", "phase9") else "0")
        command = [sys.executable, "-B", str(path)]
    elif name == "package-build":
        files.append(path)
        if desktop.HOST == "Windows":
            files += ["package.cmd", "validate-content.cmd"]
        else:
            files += ["build.sh", "validate-content.sh"]
        env["RTS_PYTHON"] = sys.executable
        command = [bash, str(path)]
    elif name == "dedicated-build":
        if desktop.HOST != "Windows":
            raise ValueError("Native dedicated binaries require Windows")
        files += [path, "validate-content.cmd"]
        tools = ["cmd.exe"]
        env["MSYS2_ARG_CONV_EXCL"] = "*"
        command = ["cmd.exe", "/d", "/c", str(path)]
    elif name == "deployment":
        files += [path, BASE / "dedicated.py", "Deployment/server.py", "Deployment/Deployment.md"]
        command = [sys.executable, "-B", str(path)]
    elif name in ("dedicated", "dedicated-editor"):
        files += [path, BASE / "packaged.py"]
        if name == "dedicated-editor" and not env.get("UE_ROOT"):
            raise ValueError("Set UE_ROOT to the editor installation")
        command = [sys.executable, "-B", str(path), name]
    elif name in ("package-smoke", "lan-host", "lan-client"):
        files.append(path)
        command = [sys.executable, "-B", str(path), args.suite]
    elif name == "framework":
        files += [BASE / "test_runner.py"]
        tools = ["awk"]
        command = [sys.executable, "-B", str(BASE / "test_runner.py"), "-v"]
    else:
        if not env.get("UE_ROOT"):
            raise ValueError("Set UE_ROOT to the Unreal installation containing Engine")
        engine = Path(env["UE_ROOT"]) / "Engine"
        project = Path("RTSmachine.uproject").resolve()
        files.append(project)
        env["RTS_PROJECT"] = project.as_posix()
        if name == "build" and desktop.HOST != "Windows":
            if args.rebuild:
                raise ValueError("Rebuild.bat requires Windows. Use an incremental build.")
            files += ["build.sh", engine / "Build/BatchFiles" / desktop.HOST / "Build.sh"]
            command = [bash, "build.sh"]
        elif name == "build":
            batch = engine / "Build/BatchFiles"
            build = batch / ("Rebuild.bat" if args.rebuild else "Build.bat")
            files += [BASE / "build.cmd", batch / "Build.bat", build]
            tools = ["cmd.exe"]
            env.update(RTS_BUILD_BATCH=str(build), MSYS2_ARG_CONV_EXCL="*")
            command = ["cmd.exe", "/d", "/c", r"Tests\Regression\build.cmd"]
        else:
            editor = desktop.editor(engine, desktop.HOST)
            env["RTS_EDITOR"] = editor.as_posix()
            files += [path, BASE / "ue.sh", editor]
            tools = ["grep", "tee", "awk"]
            if desktop.HOST == "Windows":
                tools.append("cygpath")
            if name == "modules":
                files += [BASE / "modules.py"] + REFERENCE_FIELD + THEME_ASSETS
                env["RTS_PYTHON"] = Path(sys.executable).as_posix()
            if name == "continuity":
                files += GAME_ASSETS + [BASE / "production.py"]
                tools.append("cp")
                env["RTS_PYTHON"] = Path(sys.executable).as_posix()
            if name.endswith("-campaign-integration"):
                env["RTS_PYTHON"] = Path(sys.executable).as_posix()
            if name == "performance":
                files += [BASE / "performance.py", BASE / "movement.sh", "Tests/movement_profile.cpp"]
                env["RTS_PYTHON"] = Path(sys.executable).as_posix()
                tools += ["sleep", "mkdir"]
            if name.startswith("full-"):
                tools += ["sleep", "sed", "tail", "tr", "mkdir"]
            command = [bash, "-euo", "pipefail", path.as_posix()]
    missing = [str(f) for f in files if not Path(f).is_file()]
    missing += [tool + " on PATH" for tool in tools if not shutil.which(tool)]
    if missing:
        raise ValueError("Missing dependency: " + ", ".join(sorted(set(missing))))
    return command


def record(out, report):
    tmp = out / "results.json.tmp"
    tmp.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    tmp.replace(out / "results.json")
    with (out / "results.tsv").open("w", encoding="utf-8") as stream:
        stream.write("result\tseconds\tstage\tlog\n")
        for row in report["stages"]:
            stream.write("{result}\t{seconds}\t{stage}\t{log}\n".format(**row))


def run(out, name, path, args, limit, blocked):
    case = out / name
    case.mkdir()
    logfile = out / (name + ".log")
    env = dict(os.environ, RTS_CASE_DIR=case.resolve().as_posix())
    start = time.monotonic()
    code = None
    print(f"Running {name} (limit {limit}s)", flush=True)
    with logfile.open("wb") as log:
        try:
            if blocked:
                result, reason = "SKIP", blocked
            else:
                command = prepare(name, path, args, env)
                code = execute(command, env, log, limit)
                result, reason = ("PASS", "") if not code else ("FAIL", f"exit {code}")
        except subprocess.TimeoutExpired:
            result, reason = "TIMEOUT", f"Exceeded {limit}s. Stage processes stopped."
        except (ValueError, OSError) as error:
            result, reason = "ERROR", str(error)
        if reason:
            log.write(("\n" + reason + "\n").encode())
    elapsed = round(time.monotonic() - start, 2)
    print(f"{result} {name} ({elapsed}s) {reason}", flush=True)
    if result not in ("PASS", "SKIP"):
        with logfile.open("rb") as log:
            log.seek(max(0, logfile.stat().st_size - 16384))
            print("\n".join(log.read().decode(errors="replace").splitlines()[-15:]), file=sys.stderr)
        print(f"Inspect {logfile} and {case}", file=sys.stderr)
    return dict(stage=name, result=result, seconds=elapsed, timeout_seconds=limit,
                exit_code=code, reason=reason, log=logfile.name, artifacts=name)


def main(argv=None):
    args, stages, limits = options(argv)
    if args.list:
        for name, path in stages.items():
            print(name, limits[name], "seconds", path or "")
        return 0
    base = Path("Saved/Regression")
    base.mkdir(parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(dir=base, prefix=time.strftime("%Y%m%d-%H%M%S-")))
    print(f"Regression results: {out}", flush=True)
    mode = "rebuild" if args.rebuild else "incremental" if "build" in stages else "none"
    if "dedicated-build" in stages:
        mode = "dedicated"
    if "package-build" in stages:
        mode = "package"
    report = dict(platform=desktop.HOST, suite=args.suite, build=mode, status="RUNNING", planned=list(stages), stages=[])
    with (out / "context.txt").open("w", encoding="utf-8") as stream:
        print(f"Suite {args.suite}\nBuild {mode}\nUE_ROOT={os.getenv('UE_ROOT', '')}", file=stream, flush=True)
        print(f"Platform {desktop.HOST}\nArchive {os.getenv('RTS_ARCHIVE') or '.out/Packages'}", file=stream, flush=True)
        if args.suite in ("lan-host", "lan-client"):
            print(f"Host {os.getenv('RTS_HOST_IP', '')} port {os.getenv('RTS_TEST_PORT', '17860')}", file=stream, flush=True)
        if shutil.which("git"):
            for cmd in (["rev-parse", "HEAD"], ["status", "--short"]):
                subprocess.run(["git", *cmd], stdout=stream, stderr=stream)
    if args.suite == "production":
        report["inputs"] = production.inputs()
    record(out, report)
    blocked = ""
    try:
        for name, path in stages.items():
            row = run(out, name, path, args, limits[name], blocked)
            report["stages"].append(row)
            if name in ("build", "package-build", "dedicated-build") and row["result"] != "PASS":
                blocked = f"{name} did not pass. Skipping tests against stale binaries."
            if args.suite == "fey" and row["result"] != "PASS" and not blocked:
                blocked = f"{name} failed. Fix the prerequisite before continuing game verification."
            record(out, report)
    except KeyboardInterrupt:
        report["status"] = "INTERRUPTED"
        record(out, report)
        return 130
    failed = sum(row["result"] not in ("PASS", "SKIP") for row in report["stages"])
    report.update(status="FAIL" if failed else "PASS", failures=failed)
    record(out, report)
    print(f"Failures: {failed}. Report: {out / 'results.json'}")
    return int(bool(failed))


if __name__ == "__main__":
    sys.exit(main())
