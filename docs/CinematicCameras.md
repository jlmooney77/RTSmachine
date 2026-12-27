# Phase 5.4 — Cinematic cameras

[Campaigns](Campaigns.md) · [Controls](Controls.md) · [Acceptance checklist](Testing.md#phase-54-cinematic-cameras)

## Play the examples

After building the editor target, run `bash play.sh campaign Ridgeline`. FinalStand opens with a four-second oblique view centered on your tactical focus. The tactical HUD and cursor disappear. Press Space, Xbox A or PlayStation Cross with the console closed to return early. Otherwise the view returns automatically.

Run `RTSRun FinalStand` and then `RTSCampaignNext`. IndustrialExpansion opens from the opposite side for three seconds before returning to the new mission's tactical camera.

For two players run `bash play.sh host-campaign CrossingWatch` and join from another machine with `bash play.sh join HOST_IP`. After both seats fill, each commander sees a five-second view centered on their own focus. Skip independently. The second mission, CrossingGuard, has no opening shot.

## Preview from the console

Move the camera to the desired focus and enter `RTSCameraShot 6 45 -35 3200 55`. Close the console. Use `RTSCameraReturn` for immediate release. `RTSCamera` reports whether a shot is active. Invalid requests and attempts to replace an active shot leave the current view intact.

## Author a campaign

Edit the campaign data asset under Content/Campaigns. In Cinematics → Opening Cameras add at most one row per mission. Mission IDs must belong to the campaign and match without regard to case. Leave the list empty for the normal tactical camera. Enable [Shared Playback](MultiplayerCinematics.md) for server timing and unanimous skip voting in network games.

| Field | Range | Meaning |
| --- | --- | --- |
| Seconds | 0.25 to 30 | Local player tick time |
| Yaw | −180 to 180 | Heading in degrees |
| Pitch | −85 to −10 | Downward angle in degrees |
| Distance | 300 to 12000 | Eye to focus in centimeters |
| Field of View | 25 to 110 | Lens angle in degrees |

Save the asset and run `RTSCampaignValidate ID`. A duplicate, unknown mission or invalid value rejects the campaign before launch. The camera is presentation data. Checkpoints store campaign progress and a fresh deployment plays its opening again.

## Ownership and limits

The server sends the opening parameters to seated controllers after roster deployment. Each local camera manager renders a separate static view. Tactical mouse, keyboard and gamepad input is suppressed during the shot. The simulation, console and network continue running, so keep shots short for time-sensitive openings. A simulation pause does not pause the local camera.

Release restores focus, yaw, pitch, zoom, tactical field of view and cursor visibility. Selection is retained. Partial drags and gamepad tool gestures are canceled. New camera setup and controller teardown also release ownership. For multiple shots, add [Follow Up Shots](CinematicRuntime.md) to the opening. Leave the list empty to retain single-shot behavior.
