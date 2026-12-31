# Phase 9.8 — Rules and conditions

[Phase 9](Phase9.md) · [Catalogs](EntityCatalogs.md) · [Orders](Orders.md) · [Tests](Testing.md#phase-98-rules-and-conditions)

An entity catalog can define named conditions for production, research and victory. Each use evaluates the same rule against the acting player's current simulation state. A rule cannot execute commands, change balances or call another rule.

## Try RuleKit

Launch `bash play.sh manifest RuleKit` and enter `RTSRun RuleTrial` in a fresh standalone Development game. The [script](../Scripts/RuleTrial.rts) adds a training opponent, starts a match with the factory as its objective, researches Permit and produces FieldRig. Use `RTSOutcome` for the result. The expected winner is player 1 with rule `firstrig` and 425 Metal remaining.

The automated test starts paused at tick zero. For the same timing in the packaged Windows game, run this from the project root in MSYS Bash. Adjust the archive directory if needed.

```bash
MSYS2_ARG_CONV_EXCL='*' .out/Phase98/Windows/RTSmachine.exe \
  '/Engine/Maps/Entry?RTSManifest=RuleKit' -log \
  '-ExecCmds=RTSPause,RTSRun RuleTrial,RTSOutcome,RTSStateHash,RTSSnapshotCheck'
```

| Tick | Expected observation |
| --- | --- |
| 1 | `RTSRules` reports that Opening fails. |
| 2 | The host starts the match. Permit and Deploy are rejected before any funds are held. |
| 4 | Opening passes with one RelayForge and at least 100 available Metal. |
| 5–7 | Permit reserves 25 Metal, then completes. Licensed passes. |
| 8–15 | Deploy trains FieldRig for 50 Metal. FirstRig wins with both factories still standing. |

If the simulation has already reached tick 4 before you enter the script, the first research request can succeed immediately. The exact ticks and early rejection messages above apply to the automated launch.

## Author a catalog

In **Window → RTS Workspace**, open **Catalog / TrialRules**. The example reuses the FieldOrders entities and named orders. Under **Rules**, add a condition with a unique ID and 1–16 tests. By default every test must pass. Enable **Any** to accept one or more. **Negate** inverts a single test. Tests run in the order shown and stop as soon as the result is known.

| Fact | Key | Minimum | Technology |
| --- | --- | --- | --- |
| Tick | 0 | Absolute simulation tick, starting at 1 | Empty |
| Available | Resource key | Spendable balance, up to the configured cap | Empty |
| Owned | Entity type key | Count of completed, living entities of this type | Empty |
| Researched | 0 | 1 | Completed catalog study ID |

Minimum is a positive integer. A negated minimum of 5 expresses fewer than 5. Owned excludes deposits and unfinished sites. Available excludes held funds. Identifiers start with an ASCII letter and contain up to 64 letters, digits or underscores. Lookups ignore case. The simulation stores normalized lowercase names.

Each catalog permits up to 64 conditions, 64 production bindings and 64 studies. Run **Validate all** and save before `bash validate-content.sh`. Validation checks references, test fields, budgets, prices, durations and mandatory research prerequisite cycles. Playtest alternative paths and combinations of negated conditions for reachability.

### Production

Bind a product key to a rule in **Production Rules**. Every factory producing that key uses the binding. TrialRules requires **Licensed** for product 407. Either completing Permit or owning two RelayForges qualifies. Requirements are checked when starting an order, before reserving its cost. Changes after admission do not cancel work. Rally, cancellation and refunds remain available. Diagnostic spawning bypasses production.

### Research

Add a **Studies** row with a technology ID, resource key, price, duration in ticks and optional rule ID. The catalog provides this study list to each player. Use `RTSTechTree`, `RTSResearch Permit` and `RTSCancelResearch`. The catalog study uses the same research queue and refunds as [faction technology](Research.md). Its completion becomes a fact that any number of rules can test. Rule checks apply to new research requests, including requests from scripts. Cancelling never requires the original rule to remain true.

### Victory

Set **Victory Rule** to a condition ID. Leave it empty for the existing match behavior. Rule victory requires a started match and at least two surviving sides. It is evaluated after production and combat, before research progresses. A newly completed study can therefore affect victory on the next tick. Elimination and agreed joint victory take precedence. One qualifying survivor wins. Simultaneous qualifiers draw. Mission-controlled outcomes continue to use [mission rules](MissionOutcomes.md).

## Diagnostics and compatibility

`RTSRules` prints each condition's pass or fail result and the current tick for the local Development host. The authority rechecks requests at execution. A rejected rule reports the required ID to the requesting player. The [registry](Registries.md) and [simulation archive](Serialization.md) include the compiled rules, so changing a threshold or binding changes compatibility. Existing catalogs without rules retain their original archive schemas.

`bash check.sh` tests validation, refunds, ownership, simultaneous victory, elimination priority, restore and deterministic replay. `RTS.Foundation.Conditions` validates the example and invalid drafts. Use `-RTSCreateConditions` with that editor test to generate missing fixtures from FieldOrders. The [architecture suite](Regression.md#architecture) checks the scripted result and snapshot in both builds.
