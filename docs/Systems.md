# Configurable systems

Each [game manifest](GameManifests.md) can switch combat, abilities and AI on or off. The authority reads the launch root once before configuring the simulation. The settings stay fixed for the match. A direct game launch, a legacy manifest or a launch without a manifest enables all three systems.

## Run the examples

Use a built Development Editor with `UE_ROOT` or a fresh Development archive with `RTS_ARCHIVE`. Run one command at a time.

| Command | Combat | Abilities | AI | Expected behavior |
| --- | --- | --- | --- | --- |
| `bash play.sh manifest QuietWorkshop` | Off | Off | Off | Explore the Workshop catalog on Ridge. Orders to attack, cast or inflict damage are rejected. |
| `bash play.sh manifest ManualDefense` | On | On | Off | IronFront starts BastionWatch with a passive East seat. |
| `bash play.sh manifest BasicBattle` | On | Off | On | Sentinel runs East in BastionWatch. Weapons work and abilities are disabled. |
| `bash play.sh game IronFront` | On | On | On | Legacy behavior with the strategy's normal AI and faction abilities. |

## Author a configuration

1. Duplicate a manifest under `/Game/Manifests`. Choose a distinct manifest ID, title, owned game and default entry.
2. In **Systems**, set **Enable Combat**, **Enable Abilities** and **Enable AI**. Disable both dependents before disabling combat. Abilities include damage effects and AI profiles can issue attacks. Validation rejects configurations that would leave either dependent active without combat.
3. Save and validate. Check the authority log for `RTS systems combat=0 abilities=0 ai=0` when running the minimal configuration.
4. Check that the scenario still makes sense. A destruction objective may be unreachable with weapons off. A mission that orders an attack through a trigger fails mission initialization when combat is disabled. Test the actual entry after validating the manifest.

The root controls all imported games. For example, `bash play.sh manifest QuietWorkshop NorthPack.Arena Ridge` retains QuietWorkshop's restrictions. Running NorthPack directly uses its own settings. Imports contribute games and bindings. They cannot reactivate a system. A setting permits a subsystem to run when its other prerequisites exist. Enabling AI alone does not create a profile.

## What changes during play

- **Combat off** skips weapon updates. The authority rejects attack orders before enqueueing them. Direct model calls, command replay and scripted mission attacks also check the policy. `RTSDamage` is disabled. Healing, explicit entity removal, lifetime expiry, movement and economic work remain available.
- **Abilities off** skips casting, passive responses and status updates. Ability queries return no active book. Existing faction definitions remain reusable.
- **AI off** suppresses the strategy's East AI assignment, prohibits model AI binding and skips the planner. The practice scenario still deploys its bases. Normal hosting and roster rules still apply.
- Command buttons may remain visible. The authority reports disabled commands to the caller. Dynamic interfaces are planned for [Phase 9.11](Phase9.md).

## Compatibility and tests

A non-default policy participates in the [registry fingerprint](Registries.md), simulation hash and [archive content signature](Serialization.md). Existing all-enabled hashes and archive layouts remain unchanged. Restricted scenarios use schema 3 without terrain or schema 4 with terrain. Load a save or replay with the same policy. Changing the flags requires a new match.

Run `bash check.sh` for dependency, command, mission, passive ability, replay and archive tests. Run `bash regression.sh architecture` for the [acceptance checks](Testing.md#phase-94-configurable-systems). The three sample manifests are tracked. With the editor closed, `RTS.Foundation.Systems` and the optional automation flag `-RTSCreateSystems` recreate missing examples only.
