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
