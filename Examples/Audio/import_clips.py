"""Run inside Unreal Editor with -run=pythonscript after generating the WAVs."""
from pathlib import Path
import unreal

tasks = []
for name in ("Discharge", "Ricochet", "Restore", "Latch"):
    path = "/Game/Audio/Clips/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        continue
    task = unreal.AssetImportTask()
    task.filename = str(Path(__file__).with_name(name + ".wav"))
    task.destination_path = "/Game/Audio/Clips"
    task.automated = True
    task.save = True
    tasks.append(task)
if tasks:
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for task in tasks:
        if not task.imported_object_paths:
            raise RuntimeError("Clip import failed for " + task.filename)
