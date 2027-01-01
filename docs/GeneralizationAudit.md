# Phase 9.0 generalization audit

[Phase 9 plan](Phase9.md) · [Engine architecture](EngineArchitecture.md) · [Dependency policy](SubsystemDependencies.md)

**9.15 update.** The [integration suite](Phase9Integration.md) compares the two legacy presentations and four distinct rule sets against recorded outcomes. It checks the portable movement digests separately from timings and exercises foreign profile data in the four Win64 installs. No game-specific branches were added to the runtime.

**9.14 update.** [Courier and Rolling Mill](ReferenceGames.md) share the same mobile type with different orders and costs. Intercept reuses existing AI and scenario assets. Permit changes the package configuration without new runtime code.

**9.13 update.** [Independent packages](IndependentPackages.md) resolve string references alongside Unreal dependencies. New types that use logical IDs require planner coverage. The full library remains available for development.

**9.12 update.** The [conversion provider](Extensions.md) separates recipe parsing from settlement. The core still owns the fixed two-resource transaction and archive format. More complex transaction shapes require a future contract.

**9.11 update.** [InterfaceLab](DynamicInterfaces.md) reads catalog display names, build bindings, ordered balances and price overrides. Its controller list shares command slots with the mouse HUD. Native names remain fallbacks for the original reference games.

**9.10 update.** [PlannerLab](GeneralizedAI.md) uses live sight, entity capabilities, resource prices and catalog gates. Legacy strategy profiles keep their original type keys. The new planner currently controls one opponent in a two-seat headquarters mission.

**9.9 update.** [ScenarioLab](Scenarios.md) runs SupplyLine on two layouts, reuses CrossDeck for RushOrder and remaps entity types by catalog ID. Mission slots can bind to differently named starts and passive owners. The native lobby still uses its own two seats. Fixed world coordinates and resource keys remain author responsibilities.

**9.8 update.** [Catalog rules](Rules.md) share one evaluator across production, research and victory. RuleKit demonstrates a research requirement and an alternate production path based on ownership.

**9.7 update.** [Order rules](Orders.md) cover 12 typed actions. Portable tests compare direct and planner moves, including a restricted move that leaves the factory in place. Command history verifies replay. Dynamic conditions remain scheduled for 9.8.

**9.6 update.** Prototype types moved into `RTSReference.h`. [AssemblyKit](EntityComposition.md) supplies its own keys and binds the factory product by reference. The reference mission defaults remain for 9.9.

## Findings at the Phase 8 boundary

This review covers the runtime plugin, the host module, editor dependencies and the generic scenarios. The baseline is `v0.8.15` merged into `c1cbd75`. A planned disposition identifies the first milestone responsible for the change. Retain existing examples as compatibility fixtures.

| Finding and evidence | Disposition | Proof to require |
| --- | --- | --- |
| `RTSCoreRuntime.Build.cs` includes Slate, sequencing, networking and game logic. The editor depends on runtime. | 9.1 map ownership and startup costs before extracting modules | Headless lifecycle and repeated teardown |
| `RTSModel.h` includes AI and strategy; `RTSMissionState.h` supplies shared values and identifier helpers. | 9.1 separate primitives where needed, 9.4 introduce activation policies | Minimal scenario starts without combat or AI work |
| `RTSGameDefinition.cpp` resolves global folders by ID and maps strategy access to practice or reference modes. | 9.2 preserve legacy entry resolution, 9.3 scope registry IDs | Stable selection under reordered assets and duplicate local names |
| `RTSMatch.cpp` expects the Reference faction for lobby initialization. `RTSLobby.h` uses two seats. | 9.2 declare defaults and 9.9 configure seats | Reject missing defaults and validate joins before assigning seats |
| `RTSEconomy.h` handles keyed resources. `RTSCampaign.h` still names Metal and Energy in grants, with caps of 2000 and 1000. `RTSSimulationArchive.h` serializes those fields. | 9.5 generalize grants and explicitly migrate persisted data | Restore a legacy checkpoint and transfer a third resource |
| `RTSModel.h` defines prototype types. `RTSReference.h` uses HQ key 12, fixed obstacles and stock keys 6 and 7. Faction and mission code include this helper. | 9.6 move defaults behind catalogs, 9.9 choose a catalog per scenario | Reassign keys in a new catalog without changing existing saves |
| `RTSCommandHUD.cpp` assigns native names to keys 1–8. `RTSMatch.cpp` supplies resource labels for keys 1 and 2. | 9.5 and 9.11 resolve labels from authored metadata | HUD and tooltips for a 15-resource game |
| `RTSGameDefinition.cpp` limits map overrides to catalog entries. Missions and campaigns have their own setup paths. | 9.9 compose maps with scenarios and keep legacy entry behavior | A mission running on two compatible maps |
| Command buttons and AI decisions use existing actions and typed rules. | 9.7–9.10 expose legal actions and common requirements to all command sources | Same rejected order from AI and client, with no state change |
| `RTSmachine.Build.cs` stages a fixed script list. Shared cooking folders serve multiple games. | 9.13 use manifest dependency closure, preserving the shared test archive | Inspect two separate packages for content and profile isolation |
| Named fixtures occur in test drivers, generators and smoke checks. | Keep test-only IDs scoped to those paths. Review any new runtime uses during 9.1 and 9.14. | No production fixture requirement in a minimal game |

Source names refer to [simulation headers](../Plugins/RTSCore/Source/RTSCoreSimulation/Public), [runtime headers](../Plugins/RTSCore/Source/RTSCoreRuntime/Public), [runtime implementation](../Plugins/RTSCore/Source/RTSCoreRuntime/Private) and the [host module](../Source/RTSmachine/RTSmachine.Build.cs). The report's `review_sites` records selected literal names and locations, including tests. It helps reproduce the search. It cannot identify all numeric assumptions or distinguish every test path from active code.

## Phase 8 follow-up

The mission view refresh and its local delivery guarantee are described in [Engine architecture](EngineArchitecture.md#mission-notices). The architecture suite records the active markers at each notice and checks the route in both render modes.

For timing, each reference game runs Patrol with and without `-RTSVisualSmoke` on both targets. The control keeps rendering, viewport size, mission and tactical input unchanged. Compare the peak interval and P95 separately. These consecutive runs are diagnostic measurements. Cache warmup, scheduling and differences in frame timing can affect the result. Repeated profiling is required before assigning a performance budget or attributing time to a particular rendering function.

## Win64 baseline

UE 5.9 Development, DX11, 1600 × 900 offscreen. Both binaries were built before running `RTS_ARCHIVE="$PWD/.out/Phase90" bash regression.sh architecture --skip-build`. The comparison used a distinct profile for every process. Intervals are milliseconds between tactical HUD draws. Each pair ran with capture first.

| Target | Game | Capture P95 | Control P95 | Capture maximum | Control maximum |
| --- | --- | ---: | ---: | ---: | ---: |
| Editor | Polar Field | 15.502 | 11.266 | 534.550 | 18.572 |
| Editor | Cinder Field | 11.695 | 11.681 | 389.364 | 15.903 |
| Package | Polar Field | 12.949 | 11.378 | 66.346 | 12.337 |
| Package | Cinder Field | 11.799 | 11.178 | 81.380 | 14.308 |

The large editor spikes reproduced during screenshot runs. Every control stayed below 19 ms. Use no-capture measurements for steady gameplay comparisons and retain capture runs for visual review. The capture stall remains open for profiling.

All eight Patrol sessions displayed Ridge, Beacon, Extraction and then no active marker at their respective notice callbacks. They finished at tick 96. The [Phase 8 results](PresentationIntegration.md#win64-development-baseline) recorded later wins. The tactical driver now sees the next marker immediately and can issue its next order earlier. The four scripted Ridge simulations retained both Phase 8 state hashes. This distinguishes player input timing from the fixed input comparison.
