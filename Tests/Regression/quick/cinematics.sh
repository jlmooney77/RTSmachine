# Exercise the real controller, campaign deployment and level change.
source Tests/Regression/ue.sh
log="$RTS_CASE_DIR/output.txt"
run_editor -game -NullRHI -seconds=12 -RTSCampaign=Ridgeline \
  "-ExecCmds=RTSCampaignValidate CrossingWatch,RTSCamera,RTSCameraShot 1 0 -45 1800 60,RTSCameraReturn,RTSFocus 120 -90 17,RTSCameraShot 2 90 -55 1800 50,RTSResetCamera,RTSCameraReturn,RTSCamera,RTSRun FinalStand,RTSCampaignNext"
grep -F 'Campaign validation passed: CrossingWatch' "$log"
grep -F 'Camera shot active' "$log"
grep -F 'Camera shot rejected' "$log"
grep -F 'Camera shot released focus=120.0,-90.0,17.0 cursor=1' "$log"
grep -F 'current=IndustrialExpansion results=1' "$log"
grep -F 'Camera shot acquired seconds=4.00 yaw=45.0 pitch=-30.0 range=2800.0 fov=55.0' "$log"
grep -F 'Camera shot acquired seconds=3.00 yaw=-60.0 pitch=-50.0 range=4200.0 fov=65.0' "$log"
[[ $(grep -Fc 'Camera shot acquired' "$log") == 3 ]]
[[ $(grep -Fc 'Camera shot released' "$log") == 3 ]]
