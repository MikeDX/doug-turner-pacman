# Pacman - OS21 to SDL2 Wrapper Port

This is a port of the classic Pacman game from OS21/OSPlus to SDL2, preserving the original game logic and mechanics through a wrapper layer.

## In Memory of Doug Turner (1965-2022)

This project was created in memory of **Doug Turner**, who passed away in July 2022 at the age of 57.

Doug was the original developer who created this Pac-Man implementation for the ST-Bristol site. He sent me this code over 10 years ago - a farewell gift he had crafted for colleagues at the Le Mans facility, who were receiving work transferred from the Bristol site. The game features a touching intermission scene where a photo of the Bristol site is shrunk down to a dot and eaten by Pac-Man - a playful but poignant goodbye.

I never got around to porting it from OS21 at the time. When I learned of Doug's passing, I finally made it happen. This wrapper-based port preserves his original game logic unchanged, allowing his work to run on modern systems while honoring his memory.

### Doug's Legacy

Doug was a talented programmer whose work touched many lives:

**His Classic Games (1980s):**
- **Icicle Works** - A beloved Plus/4 game that "defined childhoods" for many who played it
- **The Exploits of Fingers Malone** - A uniquely challenging platform game praised for its superb graphics
- **Prospector Pete** - A polished Mastertronic title, playable and professionally crafted

**His Remarkable Return:**
After more than 30 years away from the Commodore scene, Doug returned in 2020 with **The Pit**, a new game for the Plus/4 that delighted the retro gaming community. It showcased the same polish, passion, and technical excellence that defined his earlier work.

### Remembered by the Community

When news of Doug's passing reached the Plus/4 World forum, the tributes poured in:

> "Doug was a Legend... Icicle Works was a solid and highly polished gem that would become fondly remembered... Everything Doug did on C16/Plus4 was professional, of exceptional quality." - MIK

> "He had a heart from gold, we saw it from every comment, every reaction. I was lucky to know him, even just virtually. He will be missed by all of us." - MMS

> "Icicle works is the one game that defined my childhood... RIP Doug Turner and thank you for a good time!" - Hendriks

Doug wasn't just a skilled programmer - he was known for his kindness, enthusiasm, and genuine love for what he did. His return to game development after three decades showed that passion never truly fades.

### This Port

This OS21-to-SDL2 wrapper port preserves Doug's original Pac-Man implementation, keeping the game logic, mechanics, and rendering completely intact. The original unmodified code is preserved in the `original/` subdirectory.

It's a small tribute, but perhaps fitting - taking something that would otherwise be lost to obsolete technology and giving it new life, just as Doug gave new life to the Plus/4 scene with The Pit.

Rest in peace, Doug. Your code lives on.
## Overview

The game uses a wrapper-based approach that allows the original `pacman.c` game logic to run unchanged, with OS21/OSPlus API calls translated to SDL2 equivalents. This preserves the original game mechanics, audio mixing, and rendering logic.

## Building

```bash
make
```

This builds `pacman_wrapper` using the original `pacman.c` with the SDL2 wrapper layer.

## Requirements

- SDL2 development libraries
- SDL2_mixer (for audio)
- GCC or compatible C compiler
- Make

On macOS:
```bash
brew install sdl2 sdl2_mixer
```

## Controls

- **Arrow Keys** or **WASD**: Move Pacman
- **Escape**: Quit game
- **Window Close**: Exit application

## Technical Details

### Architecture

- **`pacman.c`**: Original game logic (minimal wrapper-compatibility changes)
- **`pacman.h`**: Game data structures and constants (wrapper-compatible)
- **`os21_wrapper.c`**: SDL2 implementation of OS21/OSPlus APIs
- **`os21_wrapper.h`**: Wrapper interface definitions
- **`original/pacman.c`**: Original unmodified source code
- **`original/pacman.h`**: Original unmodified header

### Changes Made to pacman.c

To make the original code work with the SDL2 wrapper, minimal changes were required. **No game logic, movement calculations, screen coordinates, or rendering coordinates were changed.** All changes are wrapper compatibility fixes:

1. **Binary Data Access**: Removed `&` operator from binary data symbol references (`binary_##NAME##_dat_start` instead of `&binary_##NAME##_dat_start`) because the wrapper uses array symbols, not pointers.

2. **Semaphore Type**: Changed `semaphore_t *sync_sem` to `semaphore_t sync_sem` to match the wrapper's return type.

3. **Function Visibility**: Changed `draw_bonus`, `draw_lives_and_bonus`, and `setup_level` from `static` to non-static so they can be called from the wrapper.

4. **Input Task**: Simplified `input_task` to open keyboard once and reuse the handle, which is more appropriate for SDL2's event-driven input system.

5. **VSYNC Function**: Removed `wait_for_vbi()` implementation (now provided by wrapper).

6. **Safety**: Added NULL check for `ghost_time_info` in `ghost_timer_callback` to prevent crashes.

The original unmodified code is preserved in the `original/` subdirectory for reference.

### Key Features

- **Graphics**: RGB565 frame buffer rendered via SDL2 texture
- **Audio**: 48kHz stereo audio mixing with circular buffer
- **Input**: Keyboard and joystick support via SDL2 events
- **Threading**: SDL2 threads for game, audio, and input tasks
- **Resolution**: PAL (720x576) or NTSC (720x480) via `-DPAL` flag

### Binary Data

Game assets (audio samples, bitmaps, character data) are embedded as binary symbols compiled from `.dat` files in the `original/` directory.

## Project Structure

```
dtpacman/
├── pacman.c              # Original game logic (wrapper-compatible)
├── pacman.h              # Game header (wrapper-compatible)
├── Makefile              # Build system
├── os21_wrapper.c        # SDL2 wrapper implementation
├── os21_wrapper.h        # Wrapper interface
├── LICENSE               # Non-commercial use license
├── README.md             # This file
├── original/             # Original source files
│   ├── pacman.c          # Original unmodified source
│   ├── pacman.h          # Original header
│   └── *.dat             # Binary game assets
└── ported_sdl2/          # Legacy fully-ported SDL2 version (not used)
```

## Historical Context

This code was originally developed for **OS21/OSPlus**, a real-time operating system (RTOS) designed by STMicroelectronics for set-top boxes (STBs) and embedded systems. OS21 was widely used in digital TV receivers, satellite receivers, and other consumer electronics devices, with over 400 million installations worldwide.

The original implementation ran on STB hardware with:
- **OS21/OSPlus RTOS**: A lightweight, multi-threaded operating system tailored for STB applications
- **PAL RGB565 Display**: A custom gamma graphics cell with vertical blank interrupt
- **USB Audio Adapter**: For audio output
- **USB Game Controller/Keyboard**: For input

This Pacman implementation was created by Doug Turner as a farewell gift from the ST-Bristol site to colleagues in Le Mans, demonstrating the capabilities of the OS21 platform while honoring the classic arcade game.

## License & Use Restrictions

**IMPORTANT: This code is provided for educational and non-commercial purposes only.**

See [LICENSE](LICENSE) file for complete terms and conditions.

### Intellectual Property Notice

**Pac-Man IP**: The Pac-Man game mechanics, character designs, audio, and visual elements are the intellectual property of **Namco Bandai** (or their respective rights holders). This code is a technical implementation created for internal/educational use and is not licensed for commercial distribution.

**STMicroelectronics Copyright**: Certain header files in the `original/` subdirectory are copyright of **STMicroelectronics**:
- `gamma_stm8000.h` - Copyright (C) STMicroelectronics 2003
- `gamma_sti5528.h` - Copyright (C) STMicroelectronics 2003  
- `pacman.c` - Copyright (C) STMicroelectronics Ltd. 2013

These STMicroelectronics files are included for historical reference and compatibility purposes only. All rights to these files remain with STMicroelectronics.

### Usage Restrictions

- **NO COMMERCIAL USE**: This code may not be used, distributed, or modified for any commercial purposes
- **Educational/Personal Use Only**: Limited to personal, educational, and non-commercial research purposes
- **No Redistribution**: May not be redistributed in any form that could infringe on Namco's intellectual property rights
- **Original Code Preservation**: The original unmodified code is preserved in the `original/` subdirectory for historical reference

### Legal Disclaimer

This repository includes modifications to enable operation via an SDL2 wrapper. These modifications do not alter gameplay, screen coordinates, or game logic, which remain identical to the original code. However, **any commercial use of this code or its derivatives requires proper licensing from Namco Bandai and all relevant rights holders**.

**By using this code, you agree to use it only for non-commercial, educational purposes and acknowledge that commercial use requires appropriate licensing.**

## Notes

- The original implementation used OS21/OSPlus RTOS APIs
- Display was a PAL RGB565 display with vertical blank interrupt
- Audio was handled via USB audio adapter
- Input was via USB game controller or keyboard
- All rendering is software-based (no assembler needed)
- OS21 was a successful RTOS with over 400 million installations in STB devices

