# Seven Kingdoms: Ancient Adversaries (2.15.7) — RetroFW SDL 1.2 Port

A stable **SDL 1.2** handheld port of [**Seven Kingdoms: Ancient Adversaries 2.15.7**](https://7kfans.com/) (the classic 1997 real-time grand strategy game combining empire building, diplomacy, espionage, trade, and real-time warfare) built for the **Anbernic RS-97 Plus** and compatible RetroFW handhelds.

---

## Firmware Compatibility

- **Works on ALL RetroFW 2.x firmware** — runs on **stock RetroFW 2.3** as well as **RetroFW 2.3+** (uses pure **SDL 1.2.15** `fbcon` software rendering; no SDL2 or custom kernel modules required).
- Tested on the **RS-97 Plus** (`480×320` / `320×480`); compatible with other JZ47xx RetroFW 2.x handhelds (RS-97, RG-300, LDK).

---

## Handheld Enhancements in This Port

Upstream 7KAA 2.15.7 targets desktop SDL2 + OpenAL at `800×600`. This port backports video and input to SDL 1.2, fixes MIPS unaligned memory accesses across the engine, and adds clean handheld controls without altering the base game:

- **Sharp Area-Box Full-Screen Scaling + 1:1 Tactical Zoom (`R`):** Aspect-correct `800×600 → 426×320` overview using a fast area-box scaler that preserves thin text strokes, plus an instant **1:1 pixel-sharp Zoom** toggle on the `R` shoulder button.
- **Adaptive Virtual Mouse Cursor:** Smooth D-pad / analog cursor with hold-to-accelerate precision.
- **`L`-Shoulder Tactical Shortcuts:** Hold `L` + face/D-pad buttons for one-handed speed cycling, pause, jumping to your King, General, Camp, or Raw Sites, cycling map modes, and clearing news alerts.
- **MIPS32 Stability & Save Fixes:** Full unaligned-access audit across the 7KAA codebase and fixed save-directory creation / POSIX globbing so saving and loading works cleanly on RetroFW.

*(Note: Audio is a silent stub since stock RetroFW 2.3 does not ship OpenAL, and multiplayer is compiled out.)*

---

## Install (Prebuilt OPK)

1. Download **`7kaa.opk`** from [**GitHub Releases**](https://github.com/madcatsowega/7kaa-retrofw/releases).
   - The OPK includes the complete open-source 7KAA 2.15.7 game assets (no extra files required).
2. Copy `7kaa.opk` to your SD card's games folder (e.g. `/media/RETROFW/game/` or `/media/data/apps/`).
3. Launch **7KAA** from GMenuNX.

Saves and logs are written to `$HOME/7kaa/` (visible in the handheld file manager).

---

## Handheld Controls

| Button | Action |
|---|---|
| **D-pad / Analog** | Move virtual mouse cursor (hold to accelerate) |
| **A** | Left click (hold + D-pad to box-select) |
| **B** | Right click |
| **X** | Space |
| **Y** | Shift (add to selection) |
| **R** | Toggle **Full View ↔ 1:1 Zoom** |
| **Tap L** | Cycle units / towns (`Tab`) |
| **L + A** | Cycle game speed |
| **L + B** | Toggle Pause |
| **L + X** | Jump to King (`K`) |
| **L + Y** | Jump to General (`G`) |
| **L + Up** | Jump to Raw Site (`J`) |
| **L + Down** | Jump to Camp (`F`) |
| **L + Left** | Cycle Map Mode (`E`) |
| **L + Right** | Clear News (`X`) |
| **Start** | Enter / Confirm |
| **Select** | Escape / Menu |
| **Start + Select** | Quick exit |

---

## Building from Source

Requires the standard RetroFW 2.3 SDL 1.2 toolchain (`mipsel-linux-g++`) and `mksquashfs` (`-comp gzip`):

```bash
source /path/to/retrofw-dev/env.sh
make -j$(nproc)
make opk
```

---

## Credits & License

- Upstream game & open-source assets: [**7kfans / Seven Kingdoms: Ancient Adversaries 2.15.7**](https://7kfans.com/), licensed under **GPL-2.0**.
- *Seven Kingdoms* is a trademark of Enlight Software Ltd., used by the open-source 7kfans release under Enlight's permission.

---

## About This Project

This is a personal hobby project built for my own RS-97 Plus using AI-assisted workflows, with all features and builds tested on real hardware. I'm sharing it as-is in case others find it useful, but I'm not accepting pull requests or providing ongoing support / issue triage. Feel free to fork the repository and adapt it however you like!
