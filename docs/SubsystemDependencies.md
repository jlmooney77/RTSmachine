# Subsystem dependencies

[Engine architecture](EngineArchitecture.md) · [Audit findings](GeneralizationAudit.md) · [Scanner](../Tests/Regression/architecture.py)

## Current module boundaries

| Consumer | May use | Keep out |
| --- | --- | --- |
| RTSmachine | Runtime plugin, Unreal entry points and package staging | Editor-only code in game builds |
| RTSCoreEditor | Runtime definitions, Slate, UnrealEd, PropertyEditor, workspace and asset tools | Authoritative gameplay changes |
| RTSCoreRuntime | Unreal engine, assets, networking, input, sequencing, rendering and portable code | RTSCoreEditor, project module and editor-only dependencies |
| Portable code | Reviewed standard headers and allowed portable dependencies below | UObject state, Unreal adapters and editor APIs |

The [header-only RTSCoreSimulation module](Modules.md) contains model, rules and state. RTSCoreRuntime exports the simulation include path and retains the view helpers and Unreal adapters. The standalone test compiles with the simulation path alone. The runtime still links UI, sequencing and engine dependencies.

## Portable include policy

A row identifies the consumer. A check permits direct inclusion of another header in that group. All portable cycles are rejected.

| Consumer | Model | Rules | State | View |
| --- | --- | --- | --- | --- |
| Model | yes | — | — | — |
| Rules | yes | yes | — | — |
| State | yes | yes | yes | — |
| View | yes | yes | — | yes |

- **Model** owns tick and spatial primitives, economy, navigation, combat, visibility and strategy evaluation. MissionState supplies shared value primitives used by several systems.
- **Rules** includes scenario orchestration, reference setup, lobby, player sessions, campaign and shared playback. CameraRig is portable math consumed by cinematics and playback. Review whether to separate those value types during 9.1.
- **State** includes archives, saves, command history and replay. It may serialize portable rules, including camera data, without accessing a renderer.
- **View** includes presentation transforms, selection, command panels, input, preferences and tactical projection. It may read the model. A model include of a view header fails the check.

## Running and maintaining the check

Run `python -B Tests/Regression/architecture.py` at the project root for a source-only audit. The full `bash regression.sh architecture` suite writes `boundaries/architecture.json` in the report directory. The JSON lists module roles, quoted build tokens, portable classifications, direct edges, contract versions, review sites and errors.

Classify new portable headers in `GROUPS` and review any new standard includes. Explicitly account for new adapter headers without reflected declarations. Keep dependency changes narrow and test an invalid edge in `ArchitectureTests`.

The scanner reads source text, including conditional branches. It does not expand macros, resolve arbitrary build expressions, parse C++ or prove linkage isolation. The module blacklist and sampled Unreal identifiers are guardrails. Build, cook, portable compilation and behavioral tests remain necessary.
