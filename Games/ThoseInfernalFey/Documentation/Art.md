# Trustee art direction and import

[Proving Ground](Project.md) · [Art inventory](DesignDecisions.md#art-inventory-and-direction) · [Motion profiles](../../../docs/Animation.md)

![Trustee with bent cap, pickaxe, split beard and lantern in the Proving Ground](Trustee.png)

## Visual language

Read the occupation first. The broad steel pick projects past one shoulder and the lantern hangs below the other hand. A bent cap and a basket of uneven ore points break up the overhead silhouette. Leather, bronze, moss and dark beard facets separate the warm body from the pale lamp. Reserve team color for the high cap band and both sleeves, so the player's identity remains visible when the ground marker is obscured.

![Two Trustees at 10 m camera range, gold on the left and teal on the right](TrusteeTeams.png)

The second worker is a Development test spawn. Both models use the same mesh. The left worker belongs to the other player. The right worker displays the local palette. The dark Entry map is the test stage. Terrain readability needs another pass when the skirmish map is available.

## Inspect in game

Launch `bash play.sh ThoseInfernalFey`. Select the Trustee with a left click and issue a right-click move. Use `RTSSelection` to confirm `Selected 1 #1`. To inspect the model at a fixed angle on a fresh start, enter these commands individually.

```text
RTSPause
RTSStep
RTSSelect 1
RTSFocus 0 0 85
RTSCameraShot 12 171 -20 385 56
```

After the shot ends, enter `RTSOrderAt Travel 520 0 0` and advance five times with `RTSStep`. `RTSAnimation 1` should report `TrusteeMotion state=Move age=4 offset=4.85`. Compare `RTSStateHash` before and after `RTSAnimations 0`. The hash should stay fixed. Restore motion with `RTSAnimations 1` and enter `RTSResume`.

## Source and import contract

The repository's [Duergar concept](../../../Themes/ThoseInfernalFey/art/concept/fey/Duergar.png) informed the silhouette. The [source model](../Art/trustee.py) generates original geometry and vertex colors without embedding concept pixels or third-party model files. The concept's redistribution rights have not been verified. Keep it and the retired Brownie reference outside the cooked content. The package regression allows only the seven [listed assets](Project.md#content-ownership).

The model faces +X with +Z up. Dimensions are in centimeters. At scale 1 its boots meet Z=0 and the cap reaches 176 cm. The 3,510 flat-shaded triangles use two material slots. `Facets` uses the unlit vertex-color material `M_Facet` with directional shading baked by the generator. `TeamColor` uses the live player palette. Neither mesh collision nor animation drives selection, movement or the simulation footprint.

The [editor importer](../../../Source/RTSmachine/TrusteeArt.cpp) binds a single rigid body to a ground pivot. Idle breathes over 44 ticks and travel lifts and rolls over nine. Harvest and Build are authored pose loops for preview. The game does not yet assign mining or construction tasks to this worker. Articulated hands, individual steps, tool strikes and a skeletal rig remain future work.

## Rebuild after editing the art source

Normal play uses committed assets. Close the editor, start from a clean checkout with UE 5.9 and Python 3.9+ available, and run from the project root.

```bash
bash build.sh
bash Games/ThoseInfernalFey/Art/import.sh
bash regression.sh fey
```

The script writes `Saved/TrusteeImport/Saved/Trustee.tri`, then runs only the Art automation test with `-TIFImportTrustee`. Each line contains a six-digit sRGB color or `TEAM00` and three XYZ positions in clockwise winding. Keep a grounded pivot and separate player-color faces. The importer replaces the mesh, motion clips and the Trustee's visual bindings. It creates the paint material if missing and preserves an existing expression graph. Review the asset diff before committing. Ordinary automation reads the assets without importing.

The Win64 suite needs Pillow and a graphics-capable session. It renders the same two-worker scene in the editor and the independent package. Inspect `art-*/Saved/Screenshots` inside each Fey stage if the silhouette or team thresholds fail. The test allows a second capture for cold shader compilation.
