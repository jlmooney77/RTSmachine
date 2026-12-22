# Development status

[Project home](../README.md) · [Roadmap](Roadmap.md) · [Release history](../CHANGELOG.md)

**v0.2.6 — Playable multiplayer prototype.** Building on the movement and command scripts in `v0.2.4` (`1976523`), this version adds authoritative snapshots, interpolated client visuals, local selection and server-validated multiplayer orders. It also includes the [regression runner](Regression.md) and [Windows packaging helper](Packaging.md).

## Implementation and evidence

| Area | Implementation | Evidence |
| --- | --- | --- |
| Simulation | Fixed ticks, stable IDs, 3D transforms, ownership checks and lifecycle events | [Portable tests](../Tests/model.cpp) and Unreal automation |
| Interaction | Camera, mesh picking, groups, movement, static barriers and queued orders | [Viewport tests](Testing.md) with synthetic input |
| Multiplayer | Listen server, late snapshots, interpolated client meshes and independent orders | [Two-process tests](Testing.md#multiplayer-integration) with headless and rendered clients |
| Regression | Portable, quick and full suites with per-stage logs | [Runner](Regression.md) and local results below |
| Packaging | [Win64 Development helper](Packaging.md) | Argument handling checked with a mock tool. No packaged game validated. |

## Verification record

On 2026-12-22, the Windows UE 5.9 run of `bash regression.sh full --skip-build` passed all eight executed stages. These included ten portable test groups, ten Unreal tests, the PreciseMove scenario, two viewport checks, two multiplayer configurations and the late-join check. The run used existing Development Editor binaries. The editor target had built successfully in a separate run.

The local report was `Saved/Regression/20261222-161732-yTtZpU/results.tsv`. Saved output is ignored by Git. This record describes the working tree tested at that time. For a fresh build and regression report, close Unreal Editor and run `bash regression.sh full` as described in the [release process](ReleaseProcess.md).

## Outstanding verification

- Complete [manual acceptance](Testing.md) for physical input and independent controls in two game windows.
- Check the [display matrix](Display.md) beyond the 1600 × 900 automated reference.
- Build and launch a [packaged game](Packaging.md), check cooked assets and connect a second packaged process.
- Dedicated server and client-only targets are absent. Separate deployment, visibility filtering, reconnect identity and high-population performance remain open.

See [proposed engineering work](Roadmap.md#proposed-engineering-work) and the [Phase 3 gameplay proposal](Phase3.md). Update this record with the tested revision, configuration and outstanding checks when release status changes.
