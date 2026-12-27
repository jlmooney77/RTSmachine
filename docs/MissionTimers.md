# Mission timers

The [mission panel](MissionView.md) lists permitted countdowns after objectives. Press **O** to see subsequent pages.

[Variables and visibility](MissionVariables.md) · [Launch a mission](Missions.md) · [Regression suite](Regression.md)

## Step through a countdown

Start `bash play.sh mission WatchPost`. In the host Development console enter each line separately. The exercise works even if the original countdown has expired.

```
RTSPause
RTSStartTimer Countdown 2
RTSStep
RTSPauseTimer Countdown
RTSStep
RTSTimer Countdown
RTSResumeTimer Countdown
RTSStep
RTSTimer Countdown
RTSStep
RTSTimer Countdown
RTSResetTimer Countdown
RTSResume
```

The first query shows a paused timer with one tick left. The second shows `expired remaining=0 period=2 fires=1`. The extra step leaves the count at one. Reset restores a stopped 60-tick countdown. Resuming the simulation advances other running timers, including Pulse.

## Configure the clock

In a [schema 2 definition](MissionDefinitions.md), expand **Timers**. Give each timer a unique field ID and choose its [visibility and slot](MissionVariables.md). Set Duration Ticks to a positive integer up to 2147483647. Enable Auto Start to run on deployment and Repeat to reload the same period on every expiration.

At the default 20 Hz, WatchPost and SignalRelay start Pulse every 20 ticks and Countdown once at tick 60. The deployment tick counts as tick 1. At tick 60 the server logs Countdown first and Pulse second, in case-insensitive ID order. Look for `Mission expiration id=Pulse tick=60 count=3`. SignalRelay also has 80-tick owner clocks and a 100-tick server clock.

Timers consume one tick per simulation step, including catch-up steps and the final match tick. Waiting for players and pausing the simulation consume no ticks. A manual step while paused advances running timers. A timer paused individually stays frozen across steps. Expirations produce server events and log entries. Use [Expired triggers](MissionTriggers.md) to update variables and control timers. Mission HUD widgets remain on the [roadmap](Phase4.md).

## Console reference

Use `RTSTimers` for a list or `RTSTimer ID` for one timer. Reports show phase, remaining ticks, period and expiration count. Only the local development authority can change timers during a live match.

| Command | Effect |
| --- | --- |
| `RTSStartTimer Pulse 5` | Start or restart with a five-tick period and zero fires. Preserve the authored Repeat flag. |
| `RTSPauseTimer Pulse` | Freeze a running timer at its current remaining value. |
| `RTSResumeTimer Pulse` | Continue a paused timer from that value. |
| `RTSStopTimer Pulse` | Stop with zero ticks left. Keep period and fire count. |
| `RTSResetTimer Pulse` | Stop with the authored duration remaining and zero fires. Auto Start applies on a fresh launch. |

An invalid duration, unknown ID or invalid pause or resume leaves the timer unchanged. A one-shot stays expired until controlled again. A repeating timer reports its reloaded period immediately on the expiration tick.
