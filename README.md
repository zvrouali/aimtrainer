# CS2 Aim Trainer

A lightweight, native C++ / OpenGL 3.3 aim trainer built with SDL3. Features 3D first-person weapon viewmodels loaded directly from glTF `.glb` files, CS2-style spray patterns with follow-recoil crosshair support, an in-game pause/options menu, a full crosshair customizer, and selectable arena themes.

## Screenshots

![Gameplay — Static Mode with 3D AK-47 Viewmodel](screenshots/main.png)

| Game Menu (Modes, Weapons & Themes) | Crosshair Customizer |
| :---: | :---: |
| ![Game Menu](screenshots/modes.png) | ![Crosshair Customizer](screenshots/crosshair.png) |

## Features

- **5 Training Modes**
  - **STATIC** — flick to randomly spawned targets at varying distances
  - **MOVING** — track and eliminate strafing targets
  - **AWP HOLD** — hold an angle behind walls and react as targets peek
  - **AWP FLICK** — timed reaction flicks with the AWP
  - **SPRAY** — recoil control practice with bullet decals, compensation trail, and active next-shot dot
- **13 Modeled 3D Weapons (`three_d/*.glb`)**
  - **Pistols:** CZ75-Auto, Desert Eagle, Dual Berettas
  - **SMGs:** PP-Bizon, MP7, MP9
  - **Rifles:** AK-47, AUG, Galil AR, M4A1-S, M4A4
  - **Sniper:** AWP (two-stage zoom, bolt-cycle bar, scope overlay)
  - **Heavy:** Negev
  - Custom zero-dependency `.glb` + embedded PNG loader with normal, metallic/roughness, and base color textures, rim lighting, muzzle flash, sway, recoil kick, reload, draw, and inspect (`F`) animations.
- **CS2-Style Recoil & Spray System**
  - Per-weapon recoil tables scaled in degrees with `view_recoil_tracking = 0.45`.
  - **Follow Recoil** toggle (enabled by default) so the crosshair tracks the live next-bullet point.
  - Optional custom CSV override support via `data/sprays/<Weapon Name>.csv`.
- **In-Game `ESC` Menu**
  - Switch modes, weapons, sensitivity, zoom ratio, spray distance, spray guide, and follow-recoil without memorizing hotkeys.
  - **Crosshair Customizer Tab** with live preview, sliders (size, thickness, gap, outline thickness, alpha, RGB), color swatches, presets (`CLASSIC`, `DOT`, `T-STYLE`, `BIG`), and toggles (`DOT`, `OUTLINE`, `T-STYLE`, `RECOIL`).
  - **6 Arena Themes:** `CYBER`, `LIGHT`, `DUST`, `SUNSET`, `DARK`, `FOREST`.
  - All settings persist automatically in `config/settings.ini`.

## Requirements (Windows)

- MSYS2 **UCRT64** toolchain (`g++` with C++17 support)
- **SDL3** (`-lSDL3`)
- **zlib** (`-lz`)
- OpenGL 3.3+ compatible GPU driver

## Build & Run

From PowerShell in the project root:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

This compiles `src/main.cpp` into `aimtrainer.exe`, copies `SDL3.dll` and `zlib1.dll` into the project root, and launches the app.

## Controls

| Input | Action |
| :--- | :--- |
| `ESC` | Open / close menu (unlocks cursor & pauses timers) |
| `LMB` | Fire |
| `RMB` | Scope zoom (AWP) |
| `Mouse Wheel` | Cycle weapons |
| `1–5` | Cycle weapon category (Pistol / SMG / Rifle / Sniper / Heavy) |
| `F1–F5` | Quick-switch mode |
| `R` | Reload |
| `F` | Inspect weapon |
| `G` | Toggle spray guide |
| `[` / `]` | Adjust spray distance |
| `Up` / `Down` | Adjust sensitivity |

## Project Structure

```text
aimtrainer/
├── src/
│   ├── main.cpp          # App loop, rendering, physics, HUD, and menus
│   ├── gl_util.h         # OpenGL 3.3 loader, shader helpers, and matrix math
│   ├── glb_loader.h      # glTF 2.0 (.glb) and embedded PNG loader
│   ├── recoil_data.h     # Per-weapon recoil pattern tables
│   └── font5x7.h         # Bitmap font for HUD and menus
├── three_d/              # 3D CS2 weapon models (.glb)
├── screenshots/          # README screenshots
├── config/
│   └── settings.ini      # Saved sensitivity, zoom, crosshair, and theme settings
├── data/
│   └── sprays/           # Optional custom <Weapon Name>.csv spray patterns
└── build.ps1             # Windows build & launch script
```

## Credits

The 3D Counter-Strike 2 weapon models in `three_d/` are licensed under [CC-BY-4.0](http://creativecommons.org/licenses/by/4.0/) by [blazitt](https://sketchfab.com/blazitt) on Sketchfab (see each `.glb` asset's embedded metadata for source links).
