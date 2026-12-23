# Development status

[Project home](../README.md) · [Roadmap](Roadmap.md) · [Release history](../CHANGELOG.md)

**v0.2.6 — Playable multiplayer prototype.** Building on the movement and command scripts in `v0.2.4` (`1976523`), this version adds authoritative snapshots, interpolated client visuals, local selection and server-validated multiplayer orders. It also includes the [regression runner](Regression.md) and [Windows packaging helper](Packaging.md).

**Phase 2.7.1 — Regression framework hardening (unreleased).** The [regression suite](Regression.md) now checks dependencies, enforces time limits, retains stage artifacts and writes JSON alongside TSV. The runner requires Python 3.9 or later.

## Implementation and evidence

| Area | Implementation | Evidence |
| --- | --- | --- |
| Simulation | Fixed ticks, stable IDs, 3D transforms, ownership checks and lifecycle events | [Portable tests](../Tests/model.cpp) and Unreal automation |
| Interaction | Camera, mesh picking, groups, movement, static barriers and queued orders | [Viewport tests](Testing.md) with synthetic input |
| Multiplayer | Listen server, late snapshots, interpolated client meshes and independent orders | [Two-process tests](Testing.md#multiplayer-integration) with headless and rendered clients |
| Regression | Portable, quick and full suites with per-stage logs | [Runner](Regression.md) and local results below |
| Packaging | [Win64 Development helper](Packaging.md) | Argument handling checked with a mock tool. No packaged game validated. |

## Verification record

On 2026-12-22, `bash regression.sh full --rebuild` passed all ten stages on Windows with UE 5.9. This included a clean Development Editor rebuild, portable checks, six framework tests, ten Unreal automation tests, PreciseMove, movement and selection viewports, headless and rendered multiplayer, and late joining. The expanded framework suite passed all eight tests in a separate `bash regression.sh selftest` run.

Local reports are in `Saved/Regression/20261222-193812-y9t_2bhm/results.json` and `Saved/Regression/20261222-193922-j05lwbpb/results.json`. Git ignores these reports. To repeat the fresh run, close Unreal Editor and follow the [release process](ReleaseProcess.md).

## Outstanding verification

- Complete [manual acceptance](Testing.md) for physical input and independent controls in two game windows.
- Check the [display matrix](Display.md) beyond the 1600 × 900 automated reference.
- Build and launch a [packaged game](Packaging.md), check cooked assets and connect a second packaged process.
- Dedicated server and client-only targets are absent. Separate deployment, visibility filtering, reconnect identity and high-population performance remain open.

See [proposed engineering work](Roadmap.md#proposed-engineering-work) and the [Phase 3 gameplay proposal](Phase3.md). Update this record with the tested revision, configuration and outstanding checks when release status changes.
