# Phase 5 — Cinematics and campaigns

[Roadmap](Roadmap.md) · [Campaign guide](Campaigns.md) · [Test checklist](Testing.md#phase-512-campaign-integration)

Phases 5.0, [5.1](Campaigns.md#play-a-branch), [5.2](CampaignPersistence.md), [5.3](MissionTransitions.md), [5.4](CinematicCameras.md), [5.5](CinematicRuntime.md), [5.6](Sequencer.md), [5.7](Dialogue.md), [5.8](Briefings.md), [5.9](CampaignDecisions.md), [5.10](MultiplayerCinematics.md), [5.11](CampaignAuthoring.md) and [5.12](CampaignIntegration.md) are implemented.

| Phase | Deliverable | Acceptance target |
| --- | --- | --- |
| 5.0 | Definitions and runtime | Validate all mission IDs, launch the entry, publish one authoritative result and preview the next ID. |
| 5.1 | Progression and branching | Resolve eligible next missions deterministically and reject invalid paths. |
| 5.2 | Persistence | Save and resume versioned progress, with safe handling of missing or incompatible content. |
| 5.3 | Mission transitions | Coordinate multiplayer travel and carry approved state without duplicating grants or players. |
| 5.4 | [Cinematic cameras](CinematicCameras.md) | Acquire and release the camera while restoring RTS controls and view. |
| 5.5 | [Cinematic runtime](CinematicRuntime.md) | Play, cancel and interrupt sequences without losing simulation ownership. |
| 5.6 | [Sequencer](Sequencer.md) | Resolve cooked sequences and recover from unavailable assets. |
| 5.7 | [Dialogue and subtitles](Dialogue.md) | Present timed dialogue and subtitles. |
| 5.8 | [Mission briefings and debriefings](Briefings.md) | Connect pre-mission goals and debriefs to actual results. |
| 5.9 | [Campaign decisions](CampaignDecisions.md) | Apply validated choices to future missions exactly once. |
| 5.10 | [Multiplayer playback](MultiplayerCinematics.md) | Coordinate playback and skip decisions under server authority. |
| 5.11 | [Authoring](CampaignAuthoring.md) | Validate and preview drafts and launch saved campaigns from the editor. |
| 5.12 | [Integration](CampaignIntegration.md) | Finish SignalChain on both peers in editor and packaged games and restore a saved solo decision. |
