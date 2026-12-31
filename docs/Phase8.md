# Phase 8 — Engine presentation and player interfaces

[Roadmap](Roadmap.md) · [Presentation architecture](Presentation.md) · [Acceptance checks](Testing.md#phase-80-presentation-architecture)

Phase 8 follows Track A, reusable engine development, from `v0.7.15`. Game-specific artwork, factions, story, balance and production releases belong to Track B. Use generic fixtures and existing engine examples to verify the engine.

| Milestone | Engine deliverable | Acceptance target |
| --- | --- | --- |
| [8.0 Presentation architecture](Presentation.md) | Local world profiles and visual events | Substitute a mesh without changing simulation hashes. Recover the current view after removal, replacement and replay. |
| [8.1 Themes and asset libraries](Themes.md) | Shared visual profiles and asset validation | Two profiles can style one scenario. |
| [8.2 Entity definitions and visual models](EntityCatalogs.md) | Game-selectable catalogs, named types and static meshes | Author a type with existing capabilities without adding a native class. |
| [8.3 Animation](Animation.md) | State-driven motion profiles for instanced static meshes | Interrupt an animation without changing attack resolution. |
| [8.4 Worlds and maps](Worlds.md) | Game-selected levels, world bounds, player starts and camera homes | Load an authored map on both peers. |
| [8.5 Terrain](Terrain.md) | Height grids, ground movement, placement, sight and surface picking | Agree on routes, placement and sight without rendering. |
| [8.6 Effects](Effects.md) | Visibility-filtered bursts for combat, healing and construction | Hidden enemies reveal no effects. |
| [8.7 Audio](Audio.md) | Local spatial audio and channel settings | Respect player visibility and mute settings. |
| [8.8 Front end](FrontEnd.md) | Game discovery and menu flow | Launch and exit a scenario without the console. |
| [8.9 HUD](HUD.md) | Contextual controls | Finish a match through validated UI actions. |
| [8.10 Tactical map](TacticalMap.md) | Filtered contacts and map orders | Issue accurate orders across display sizes. |
| [8.11 Settings and accessibility](Settings.md) | Persistent input and display preferences | Restore preferences across restarts. |
| [8.12 Multiplayer interface](MultiplayerUI.md) | Hosting, joining and recovery | Two players complete a match through menus. |
| [8.13 Authoring](Authoring.md) | Workspace previews and validation | Preview and test reusable assets. |
| [8.14 Reference content and validation](ReferenceContent.md) | PolarField and CinderField | Complete Patrol in both games and match Ridge state hashes at ticks 22 and 23. |
| [8.15 Integration](PresentationIntegration.md) | Editor and Development package comparison | Compare rendered HUD coverage, timing, Patrol victories and Ridge hashes on each desktop host. |

8.0 through 8.15 cover engine infrastructure and generic examples. See [development status](DevelopmentStatus.md) for verified targets and outstanding acceptance checks.
