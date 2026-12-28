# Phase 3.7 — Basic combat

[Controls](Controls.md) · [Health](Health.md) · [Movement](Movement.md) · [Multiplayer](Multiplayer.md)

## Try the two examples

Start a fresh Development game on Entry with the default rules for each example. Wait for the starter vehicle. Open the console with the tilde key and run one command. Close the console to watch. Filter the Output Log by `LogRTS` to see the individual shots.

| Example | Expected result |
| --- | --- |
| [RTSRun Combat](../Scripts/Combat.rts) | Soldier #2 advances 400 cm and stops at (-200, 400, 0). Worker #3 drops from 80 to 65 HP on the first shot. Six shots, 20 ticks apart, remove the worker and clear the order. |
| [RTSRun CeaseFire](../Scripts/CeaseFire.rts) | A friendly target is rejected. The soldier hits an enemy once, stops, receives a new attack order during cooldown and stops again. The enemy still has 65 HP after 25 more ticks. |

## Give the order yourself

In a fresh game, enter these commands on the host, one line at a time.

```text
RTSPause
RTSSpawnAt 5 -600 400 0
RTSSpawnEnemy 3 600 400 0
RTSStep
RTSSelect 2
RTSAttack 3
RTSResume
```

Alternatively, after selecting the soldier, close the console and right-click the enemy worker. Resume the simulation to see movement. The **3** in `RTSAttack 3` is the enemy's entity ID. Use `RTSStats` on the host to check IDs. Type key 5 is the native soldier. The default starter has no weapon.

- Press **X** or enter `RTSStop` to disengage. A new move, including Shift+right-click, also replaces the pursuit. A valid attack replaces any previous route.
- `RTSCombat` lists the selected units' target IDs and earliest next firing ticks. Target 0 means idle. A firing tick of 0 means no shot has been fired. A past firing tick means the weapon is ready.
- Use `RTSHealth 3` to inspect HP. Toggle `RTSLabels` for HP and the active target above the attacker. Hits apply immediately. There are no projectile effects or automatic retaliation.
- `RTSSpawnEnemy key X Y Z` creates a free, passive opponent for Development host testing. It has no player controller. In normal multiplayer use a [trained soldier](Production.md) and target another player.

## Combat rules

The server checks selection ownership, capability and target identity. Attackers need positive damage, range and cooldown. Unfinished sites cannot fire. Hostile units, depots, sites and buildings are eligible targets. In [visibility strategies](Visibility.md) losing contact cancels pursuit and prevents further shots. A [truce or alliance](Diplomacy.md) stops pursuit before the next shot. Friendly entities, the attacker itself and shared resource deposits are excluded. Invalid orders preserve the current assignment. In mixed selections each owned unit is evaluated separately.

The native soldier has 150 HP, moves at 500 cm/s and deals 15 damage every 20 ticks. At the default 20 Hz that is one shot per second. Range is inclusive at 800 cm between entity centers in XYZ. A height difference counts toward range. Terrain and buildings constrain movement. This version has no line-of-sight check, so a shot can cross a barrier.

A mobile attacker approaches a point within range using the navigation graph. It replans if the previous endpoint no longer reaches the moving enemy. An unreachable approach reports Blocked. A stationary weapon can fire only from its current position. The server checks range before movement, so arriving this tick permits a shot on the next tick. Stopping, moving or switching enemies preserves the weapon cooldown.

The server resolves attackers in increasing entity ID order. A lethal hit takes effect immediately, so an attacker killed earlier in the tick cannot return fire. All survivors pursuing the lost target stop before movement. They do not acquire another target automatically. [Destruction](Health.md) handles refunds and state cleanup. An active [match](Outcome.md) resolves defeat after the tick completes.
