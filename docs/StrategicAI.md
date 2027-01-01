# Phase 6.12 — Strategic AI

[AI framework](AIFramework.md) · [Research](Research.md) · [Acceptance tests](Testing.md#phase-612-strategic-ai)

For scenarios with custom entity types and resources, use [generalized AI](GeneralizedAI.md). The reference strategies below retain their original loadouts.

## Play West against Academy

Run one of these commands from the project root. Use a built editor with `UE_ROOT` set or point `RTS_ARCHIVE` to a Development archive. In a listen match use `host-strategy` instead of `strategy`. Additional players observe. The HUD names the East profile.

| Launch | Profile | Opening |
| --- | --- | --- |
| `bash play.sh strategy FirstStrike` | [Raider](../Content/AI/Raider.uasset) | Attacks as soon as one soldier deploys. |
| `bash play.sh strategy TwinSpear` | [Marshal](../Content/AI/Marshal.uasset) | Sends the first soldier to assemble near the river and commits when two are available. |

Both sides start with three workers, a depot, a headquarters, 1,100 Metal and 400 Energy. Start gathering immediately. Try researching Metallurgy, then Armaments while a worker builds a factory. Keep the factory exit clear and intercept East before it reaches your workers. Victory still depends on headquarters survival.

For a hands-off demonstration, start a fresh match and enter `RTSRun FirstStrike` or `RTSRun TwinSpear` in the **~** console. The corresponding script resumes play and samples the opening at 120 and 340 ticks after launch. It leaves your units idle and the game running. If you take no action East should win. The scripts issue no resource grants, spawns or damage.

## Read the plan

Run `RTSAIStatus` on the Development host. The first line shows decisions, movement, attack orders, rejected orders and the last planning tick. The second shows accepted research starts, construction starts, training orders, gather or delivery orders and whether the assault has launched. These counters describe orders. Check the world or the match result for completions. Observers receive the public profile ID without private diagnostics.

1. Every ten simulation ticks East reviews its own available funds, active jobs, research and live sight. Each example permits three orders per decision, with one slot reserved for combat or movement. Commands execute on the following tick.
2. Idle workers prefer visible deposits of a resource without an assigned gatherer, then the nearest deposit. Workers unload at an owned depot through the normal delivery system. The planner can reassign a miner to construction.
3. East requests the next affordable research step. When no research purchase is issued it can train an unlocked soldier or start a factory followed by a forward outpost. One purchase per decision avoids spending pending funds twice. A missing building can be rebuilt when affordable.
4. Live soldiers plus queued recruits count toward the training target. Only deployed soldiers count toward launch. Soldiers defend against visible hostiles while assembling. Once launched they continue after losses, with replacements when affordable. Losing the entire force resets assembly.
5. The attack post is a map coordinate. East can march toward it under fog. A new attack order requires a visible hostile in engagement range and favors the match objective, then distance and entity ID. Existing combat, diplomacy and sight rules control pursuit. The simulation stops planning at match end.

## Author a profile

Create a `URTSAIProfileDefinition` under `/Game/AI`. Keep the [base profile rules](AIFramework.md) and set the following fields. The two examples differ in ID and wave size.

| Field | Example | Meaning |
| --- | --- | --- |
| AttackWaveSize | 1 or 2 | 1–16 enables strategic planning. Zero retains guard or patrol behavior. |
| OrdersPerDecision | 3 | Strategic profiles require 2–16. |
| DecisionTicks / EngagementCm | 10 / 1400 | Planning cadence and maximum acquisition distance. |
| ResearchOrder | Metallurgy, Armaments | Up to 32 distinct faction technologies in prerequisite order. Include all gates for soldier type 5. |
| FactorySite | (−700, 1300, 0) | Factory type 4. Leave its positive X exit clear. |
| OutpostSite | (−850, 250, 0) | Forward type 11 building providing sight. |
| AssemblyPoint | (0, 550, 0) | Destination while waiting for the wave. |
| Posts | (400, −2050, 0) | Exactly one attack destination. Positions are XYZ centimeters. |

Set the strategy's `EastAIProfile` to the profile ID, enable sight and choose an East faction with a starting worker (3), both building permissions and soldier production. The examples use Academy for both seats. Run `RTS.Foundation.StrategicAI` with `-RTSCreateStrategicAIExamples` to create missing examples in the editor.

This planner uses fixed sites and a finite resource supply. Placement and path checks still apply at execution. An occupied site can delay construction, and an unreachable target or exhausted deposits can prevent a win. It does not choose alternate sites, create replacement workers or plan diplomacy. Use the idle-opponent tests as a baseline for authored openings.
