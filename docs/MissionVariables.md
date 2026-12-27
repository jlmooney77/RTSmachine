# Mission variables

`RTSMissionView` lists [locally visible variables](MissionView.md), including on the listen host. Administrative queries retain authority access.

[Launch a mission](Missions.md) · [Starting rosters](MissionRosters.md) · [Timers](MissionTimers.md)

## Try WatchPost

Run `bash play.sh mission WatchPost` from the repository root after [building the editor](Missions.md). Open the Development console with the tilde key. Enter one command per line.

```
RTSVariables
RTSVariable Scout
RTSSetVariable Ready true
RTSAddVariable Supplies -3
RTSAddVariable Multiplier 0.125
RTSVariable Multiplier
```

Expect a binding for WestScout, Ready set to true, 7 Supplies and a multiplier of 1.375. Try `RTSSetVariable Multiplier 1.0001`. The host rejects the extra decimal place and the previous value remains intact. Relaunch to restore the asset defaults. These fields store mission data. Changing Supplies leaves the economy balances untouched.

## Author a field

Duplicate WatchPost under **Content → Missions**, choose a unique Mission Id and leave Schema Version at 2. Expand **Variables** and add an element. Fill in the field ID, visibility, optional slot, kind and initial value. Save and [launch by ID](Missions.md). Schema 1 requires empty Variables and Timers arrays.

Use up to 64 variables and 32 timers per definition. Both arrays share a case-insensitive namespace. Start each ID with an ASCII letter and use at most 64 letters, digits or underscores in total. Each field has one value. For independent player scores declare separate fields such as WestScore and EastScore.

| Kind | WatchPost default | Accepted input |
| --- | --- | --- |
| Boolean | Ready = false | true or false, ignoring case |
| Integer | Supplies = 10 | Whole numbers from -2147483648 to 2147483647 |
| Fixed | Multiplier = 1.250 | Exact thousandths from -2147483.648 to 2147483.647, up to three fractional digits, no exponent |
| Name | Sector = North | Same identifier syntax as field IDs |
| Entity | Scout = WestScout | A declared starter or placement ID |
| Player | Commander = West | A declared slot ID |

References resolve by name, ignoring case. Inspect the current numeric binding with `RTSVariable Scout` or `RTSVariable Commander`. A starter's recorded ID survives its destruction. Check the entity separately before relying on it being alive.

The local authority can use `RTSSetVariable ID value` for any kind or `RTSAddVariable ID delta` for Integer and Fixed. Unknown references, incompatible input and arithmetic overflow leave the current value unchanged. Changes are disabled while waiting for players and after the match ends. Use the console directly for these commands. The command script language has its own [supported instructions](Scripts.md).

## Test visibility with SignalRelay

Run `bash play.sh host-mission SignalRelay` and then `bash play.sh join` from another terminal. Open the remote console after deployment. Run `RTSVariables` and `RTSTimers`. These commands request a fresh report from the server each time.

| Visibility | Remote East player | Observer |
| --- | --- | --- |
| Everyone | Supplies, Pulse and other public fields | Public fields |
| SlotOwner | EastScore = 11 and EastClock | None of the owner fields |
| ServerOnly | No Reserve or InternalClock | None of the server fields |

Leave Slot Id empty for global fields. A supplied slot must exist and SlotOwner requires one. The host can inspect all fields. On East, `RTSVariable WestScore` and `RTSTimer InternalClock` return the same “Mission field unavailable” response as an unknown ID. Remote writes have no effect.

Visibility controls runtime reports. Cooked assets include the declarations and initial values, and server logs include timer expirations. Keep secrets out of mission assets.
