# Chaos Legion — Recomp (Linux)

Unofficial reverse-engineering / recompilation project of **Chaos Legion** (PC, Capcom 2003) for modern Linux.

[![Status: Early Development](https://shields.io)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Platform: Linux](https://img.shields.io/badge/platform-Linux-blue)](https://www.linux.org/)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)](https://en.cppreference.com/w/cpp/17)
[![OpenGL 3.3](https://img.shields.io/badge/OpenGL-3.3-green)](https://www.opengl.org/)

> 🚧 **Early Development Notice:** This project is currently in an **early stage of development and is not yet playable**. Core engine systems, enemy AI, animations, combat, and audio are still missing or incomplete. At this stage, it is primarily intended for reverse-engineering research, testing, and development.

---

## ⚠️ Legal disclaimer

**This repository does NOT contain any original Capcom game assets** — no `.exe`, no `.dll`, no `TIM/`, `model/`, `BG/`, `sound/`, `MOVIE/` files. To run this project you must provide game data from your **own legally obtained PC copy** of *Chaos Legion*.

The authors do not promote or condone piracy in any way.

*Chaos Legion* is a trademark of Capcom Co., Ltd. © Capcom Co., Ltd. All rights reserved.

---

## 🎯 Goal

This project aims to **recompile the original engine** to native C++/OpenGL, preserving the original game logic, formats, and rendering pipeline. Unlike emulators or source ports, the goal is a **clean-room recompilation** based on static reverse engineering with Ghidra.

**Not** a port of a decompiled source — every file format and function is mapped from the original binary.

---

## 📦 What's inside

| Module | Status | Description |
| :--- | :---: | :--- |
| **`.CPC` parser** | ✅ | 3D model format (vertices, UVs, embedded TGA) |
| **`.PAC` parser** | ✅ | Stage package (16×16 grid, CLM, terrain) |
| **`.GCS` parser** | ✅ | Collision grid + STG bytecode |
| **`.TGA` loader** | ✅ | Palette / RLE / raw |
| **STG VM** | 🟡 | 68 opcodes extracted, partial execution |
| **Shaders SM1.x → GLSL** | 🟡 | 46 shaders extracted, 5 translated |
| **Stage loader** | ✅ | GCS + PAC + terrain + spawn queue |
| **Player** | ✅ | Model, WASD movement, stats |
| **HUD** | ✅ | Bars, icons, bitmap text |
| **Enemies** | 🟡 | Stubs (IA pending) |
| **Legions** | 🟡 | Stubs |
| **Save games** | ❌ | Not implemented |
| **Audio `.ogg`** | ❌ | Not implemented |
| **Enemy IA** | ❌ | Pending |
| **Animation** | ❌ | Pending (skeleton + keyframes) |

Legend: ✅ working · 🟡 partial · ❌ not implemented

---

## 🚀 How to build (Linux)

### Prerequisites

- CMake 3.20+
- C++17 compiler (GCC 11+ or Clang 14+)
- SDL2, SDL2_mixer
- OpenGL 3.3+ (Mesa or proprietary driver)
- GLEW
- GLM (header-only)
- FFmpeg (libavcodec, libavformat, libavutil, libswscale)

On Debian/Ubuntu:

```sh
sudo apt install build-essential cmake \
    libsdl2-dev libsdl2-mixer-dev \
    libgl1-mesa-dev libglew-dev libglm-dev \
    libavcodec-dev libavformat-dev libavutil-dev libswscale-dev
```

### Build

```sh
cd recomp
mkdir -p build && cd build
cmake ..
make -j\$(nproc)
```

Produces:

- `build/ChaosLegion` — main executable
- `build/ModelDebugger`, `build/TextureViewer`, `build/TgaViewer`, `build/TestGcs`, `build/TestPac`, `build/DebugUV`, `build/UVViewer` — developer tools

### Run

```sh
cd /path/to/Chaos Legion/
/path/to/recomp/build/ChaosLegion
```

**Important:** the game must be run from the **Chaos Legion PC directory** (where `ChaosLegion.exe`, `BG/`, `TIM/`, `model/` reside) so the relative paths resolve.

---

## 🎮 How to play

| Key | Action |
| :--- | :--- |
| **W / S** | Move forward / backward |
| **A / D** | Rotate |
| **Esc** | Back to title / main menu |
| **Enter** | Confirm |
| **Arrow keys** | Menu navigation |

---

## 🧪 Developer tools

| Tool | Path | Purpose |
| :--- | :--- | :--- |
| `ModelDebugger` | `build/ModelDebugger` | View a `.cpc` model (Sieg: `model/cpc/p000.cpc`) |
| `TextureViewer` | `build/TextureViewer` | Inspect `TIM/COCK/CCCM_08.tga` (HUD bars) |
| `TgaViewer` | `build/TgaViewer` | Browse all `extracted_tgas/*.tga` |
| `DebugUV` | `build/DebugUV` | UV coordinate debugger (font `CCFNT00.tga`) |
| `UVViewer` | `build/UVViewer` | UV map viewer |
| `TestGcs` | `build/TestGcs BG/G00.GCS` | Dump `.GCS` header + STG events |
| `TestPac` | `build/TestPac BG/st01.pac` | Dump `.PAC` header + grid + terrain |

---

## 📖 Documentation

See [`docs/`](docs/) for the full reverse-engineering log, format specs, and architecture notes.

Quick links:

- [REVERSE_ENGINEERING_LOG.md](docs/REVERSE_ENGINEERING_LOG.md) — chronological log
- [01-mapa_motor.md](docs/01-mapa_motor.md) — engine map
- [02-formato_cpc.md](docs/02-formato_cpc.md) — `.CPC` format
- [05-formato_gcs.md](docs/05-formato_gcs.md) — `.GCS` format
- [06-formato_pac.md](docs/06-formato_pac.md) — `.PAC` format
- [08-vm_stg.md](docs/08-vm_stg.md) — STG VM spec

---

## 🗺️ Roadmap

### Milestone 1 — Core (✅)

- [x] Parse `.CPC` / `.PAC` / `.GCS`
- [x] Load Sieg model with texture
- [x] Render terrain
- [x] Basic stage loading
- [x] Player movement + camera

### Milestone 2 — STG VM (🟡)

- [ ] Implement all 68 STG opcodes
- [ ] Spawn enemies from STG
- [ ] Open doors on objectives
- [ ] Camera transitions

### Milestone 3 — Enemies (🟡)

- [ ] Enemy IA
- [ ] Spawner (generador)
- [ ] Target system
- [ ] Legions (Thanatos, Byakhee)

### Milestone 4 — Polish (❌)

- [ ] Save games
- [ ] Audio `.ogg`
- [ ] Enemy animations
- [ ] Cloth physics
- [ ] Shadow volumes

---

## 📄 License

[MIT](LICENSE) — see the LICENSE file.

---

## Credits

- **Capcom** for *Chaos Legion* (2003)
- **Ghidra** for the reverse engineering framework
- **DeepSeek** (AI assistant) for the reverse engineering assistance, code generation, format analysis, and debugging throughout the project
- **SDL2**, **GLEW**, **GLM**, **FFmpeg**, **stb_vorbis** for the libraries
- **The community** for the tools and documentation
