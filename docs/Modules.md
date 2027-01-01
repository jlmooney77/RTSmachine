# Phase 9.1 — Modular engine architecture

[Phase 9](Phase9.md) · [Dependencies](SubsystemDependencies.md) · [Testing](Testing.md#phase-91-modular-engine-architecture)

[RTSExchange](Extensions.md) depends on RTSCoreRuntime. The runtime owns the versioned provider registry. RTSCoreSimulation consumes only compiled values.

## Which boundary should I use?

| Work | Location | Contract |
| --- | --- | --- |
| Authoritative rules, ticks, sessions, saves, replay | [RTSCoreSimulation](../Plugins/RTSCore/Source/RTSCoreSimulation/Public) | Header-only C++17, standard library, no Unreal include path |
| Unreal world ownership, transport, asset binding, controls and drawing | [RTSCoreRuntime](../Plugins/RTSCore/Source/RTSCoreRuntime) | Public dependency on RTSCoreSimulation, no editor dependency |
| Authoring and validation tools | [RTSCoreEditor](../Plugins/RTSCore/Source/RTSCoreEditor) | Depends on the runtime adapter |
| Game launcher and staged scripts | [RTSmachine](../Source/RTSmachine) | Consumes runtime interfaces |

The [simulation build rules](../Plugins/RTSCore/Source/RTSCoreSimulation/RTSCoreSimulation.Build.cs) declare an Unreal Build Tool external module. It exports one header directory. There is no simulation DLL, reflected class, startup hook or entry in the plugin's list of loadable modules. The [runtime entry point](../Plugins/RTSCore/Source/RTSCoreRuntime/Private/RTSCoreRuntime.cpp) registers the existing network version independently of match construction.

The portable model, rules and state groups moved together because the archive, history and scenario code share value types and inline implementations. The portable view group stays in RTSCoreRuntime. [Include checks](SubsystemDependencies.md) enforce the finer dependencies within those groups. The Unreal runtime still links rendering and audio support. A dedicated world skips the local presentation subsystem, which owns its mix, cache and event bindings.

## Using the simulation

Unreal consumers of RTSCoreRuntime retain the same header names through its public dependency. A new module that only needs the model can depend directly on `RTSCoreSimulation`. For C++17 outside Unreal, replace the previous runtime include path with `Plugins/RTSCore/Source/RTSCoreSimulation/Public`. Add the runtime public path only for portable view helpers. No asset paths, simulation versions, wire versions, save formats or replay formats changed.

`bash check.sh` builds [an isolated authority test](../Tests/authority.cpp) before the existing portable suite. A compiler with a C++17 standard library can also run it separately from the repository root.

```bash
mkdir -p .build
c++ -std=c++17 -IPlugins/RTSCore/Source/RTSCoreSimulation/Public Tests/authority.cpp -o .build/authority
.build/authority
```

## Authority lifecycle

Each match owns one [authority lifecycle](../Plugins/RTSCore/Source/RTSCoreSimulation/Public/RTSAuthorityLifecycle.h) and one model. The lifecycle controls host admission and publication. The model's phase still describes gameplay, including waiting, saving, pause and completion. The host lifecycle stays outside snapshots and simulation hashes.

1. **Cold → Starting.** Start once with a fresh model. The Unreal adapter resolves launch options, definitions and terrain, configures economy and factions, then prepares mission, campaign and player settings.
2. **Starting → Ready.** Both the configuration callback and model initialization must succeed. Only then can the match seed its authority snapshot and enable admission and ticking. A campaign or lobby may still be waiting for players.
3. **Starting or Ready → Failed.** Initialization errors and local profile rejection close the authority gate. A partially initialized model shuts down. Remote admission rejection remains local to the rejected connection.
4. **Ready or Failed → Stopped.** EndPlay closes the gate, ends an outstanding capture if necessary and stops the model. Repeated stops are harmless. Use a fresh pair for a new world. A failed start cannot restart the same lifecycle.

Inspect `RTS authority lifecycle=` in the log and use `-LogCmds="LogTemp Verbose"` for presentation start and stop records. Initialization errors include their own reason. The lifecycle guard does not undo arbitrary changes to external objects in custom callbacks.

## Regression evidence

Run `bash regression.sh architecture` with the [integration prerequisites](PresentationIntegration.md). The `modules` stage starts a dedicated editor world on loopback and then travels from ReferenceField to Polar Field and back. It checks authority startup and teardown, presentation exclusion on the server and local subsystem teardown across travel. See [the lifecycle checker](../Tests/Regression/modules.py) and [manual acceptance](Testing.md#phase-91-modular-engine-architecture).

The dedicated check uses UE's editor server mode. The independent C++ executable proves the simulation header boundary. A native server package requires its own build and deployment checks.
