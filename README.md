# CHIP-8 Emulator

A CHIP-8 emulator written in C++ with SFML for graphics and input.

I followed Austin Morlan's tutorial, [Building a CHIP-8 Emulator](https://austinmorlan.com/posts/chip8_emulator/), and used SFML for the window because I'm comfortable with it.

you will find many personalized comments in there , i put them there to document as i learnt the chip8 working

**Note:** there is no sound. The sound timer counts down, but nothing is played.

## Images
<img width="1476" height="778" alt="image" src="https://github.com/user-attachments/assets/0009d3d6-531c-4ac1-83ed-bd6d462e90c0" />


## Requirements

- A C++17 compiler (for example `g++`)
- CMake 3.20 or newer
- SFML 3 (System, Window, Graphics, Audio and Network modules)

## Compile
[i compiled this on fedora, dont know about windows sorry]
```bash
cmake -B build -DCMAKE_PREFIX_PATH=$HOME/sfml                                      40s 16:32:25
cmake --build build -j$(nproc)
```

## Run

```bash
./build/demo <delay-in-ms> <path-to-rom>
```

For example: `./build/demo 2 roms/test.ch8`. A larger delay runs slower. ROMs are not included.

## Controls

The CHIP-8 keypad is mapped to the left side of the keyboard. Press `Esc` to quit.

```
CHIP-8        Keyboard
1 2 3 C       1 2 3 4
4 5 6 D       Q W E R
7 8 9 E       A S D F
A 0 B F       Z X C V
```
