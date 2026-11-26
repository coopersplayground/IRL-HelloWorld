# IRL-HelloWorld — agent notes

- Engine: UE 5.8 launcher install at `C:\Program Files\Epic Games\UE_5.8` (no dedicated-server builds without a source engine).
- Build (editor must be closed, also kill `LiveCodingConsole.exe`):
  `Build.bat IRLHelloWorldEditor Win64 Development -Project=<uproject> -WaitMutex`
- Visual check without the user: `powershell -ExecutionPolicy Bypass -File Tools/shot.ps1 [-At "X,Y,Yaw,Pitch"]`
  builds, runs the game with `-IRLShot`, and writes `Saved/Screenshots/WindowsEditor/HighresScreenshot00000.png`.
  The game window takes real mouse/keyboard input while it runs.
- Materials are generated, not hand-made: edit `Tools/make_materials.py`, then run
  `UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<abs path to Tools/make_materials.py>`.
- World content (terrain, water, nodes, trader, player start) is spawned in code by `ASurvivalGameMode`; the map is the engine's OpenWorld template.
- Procedural mesh triangles must be wound (I00, I11, I10) to face up; the reverse is culled from above.
- Rendering needs SM6 (`D3D12TargetedShaderFormats=PCD3D_SM6`) plus `r.Nanite.Foliage`; without them the Megaplant trees draw as triangle shards (Nanite fallback mesh).
- Never load third-party assets (Megaplant, grass library) in a class constructor: the CDO is built before the PCG/vegetation plugin modules load and the game asserts on startup. Load at spawn time (`AResourceNode::LoadOptionalAssets`, `ATerrainActor::ScatterGrass`).
- `Content/Fab`, `Content/Megaplant_Library`, `Content/PN_GrassLibrary` are Fab downloads (~1.8 GB), not committed; code falls back to shape-built trees/bushes when they are missing.
- `Tools/shot.ps1 -Delay <sec>` sets when the screenshot fires; the run log (`%TEMP%\irl_run.txt`) includes "IRLShot average FPS".
