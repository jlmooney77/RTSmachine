# Phase 7 — Production readiness

[Roadmap](Roadmap.md) · [Development status](DevelopmentStatus.md) · [Release process](ReleaseProcess.md)

Phase 7 builds on v0.6.15. The [production integration suite](ProductionIntegration.md) ties the milestones together. Track outstanding manual and platform checks in [development status](DevelopmentStatus.md).

| Phase | Deliverable | Acceptance target |
| --- | --- | --- |
| 7.0 | [Runtime architecture hardening](Runtime.md) | Match and owner identities, sequenced orders, lifecycle guards, version checks and comparable model hashes. |
| 7.1 | [Simulation state serialization](Serialization.md) | Restore a complete, validated snapshot and compare subsequent ticks. |
| 7.2 | [Save and load](SaveLoad.md) | Resume a mid-battle save in a new process. Preserve legacy campaign checkpoints. |
| 7.3 | [Command history and determinism](CommandHistory.md) | Replay authoritative input and locate the first divergence. |
| 7.4 | [Replay viewer](ReplayViewer.md) | Seek, change speed and preserve the permitted perspective. |
| 7.5 | [Player identity and sessions](PlayerSessions.md) | Bind authenticated profiles to reserved seats independently of connections. |
| 7.6 | [Reconnection and late join](Reconnection.md) | Restore orders and private intelligence to the correct participant. |
| 7.7 | [Multiplayer lobby and match configuration](Lobby.md) | Configure maps, factions, teams, observers and readiness. |
| 7.8 | [Dedicated server deployment](../Deployment/Deployment.md) | Operate and recover an independent server. [Clean-machine acceptance](Testing.md#phase-78-dedicated-server-deployment) remains pending. |
| 7.9 | [Profiling and optimization](Performance.md) | Compare repeatable CPU, memory, network and frame measurements. |
| 7.10 | [Large-scale simulation](Scale.md) | Establish capacity with moving armies and endurance runs. |
| 7.11 | [Advanced editor tools](Editor.md) | Create and test related assets in a unified editor. |
| 7.12 | [Content validation](ContentValidation.md) | Reject invalid dependencies before packaging. |
| 7.13 | [Game definitions](GameDefinitions.md) | Run distinct data-driven games without engine modifications. |
| 7.14 | [Release engineering](ReleaseEngineering.md) | Produce versioned, reproducible packages for verified platforms. |
| 7.15 | [Production integration](ProductionIntegration.md) | Verify recovery, replay, multiplayer, authoring and endurance together. |
