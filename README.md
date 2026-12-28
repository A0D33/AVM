# AVM ( A0D33 VM :D )
is a small 16-bit word-addressed, little endian rom format, VM written in C for learning CPU.

- Fixed-width 16-bit instructions, 8 registers
- 128 KiB word-addressed memory per ROM
- 240x320 VRAM with RGB565 color format
- Arithmetic, logic, shifts, branches, and function calls

## Requirements
- Linux/Android OS
- C compiler
- Raylib
- Ffmpeg ( Optional )

## Build
```bash

$ ./build.sh

```

## Usage
```bash

$ ./build/avm <rom-path.rom> [ --gui ]
$ ./build/avm ./example/hello.rom                # print a "Hello, World!" string
$ ./build/avm ./example/function.rom             # not a gui rom
$ ./build/avm ./example/dot.rom --gui            # draw a red dot at  x:0 y:0
$ ./build/avm ./example/line.rom --gui           # draw a red horizontal line at x:0
$ ./build/avm ./example/triangle32.rom --gui     # draw a rotated RGB triangle with 32 frame
$ ./build/avm ./example/triangle16.rom --gui     # draw a rotated RGB triangle with 16 frame
$ ./build/avm ./example/triangle-bonus.rom --gui # BONUS !!!
$ ./build/avm ./example/Bad-Apple --gui          # BONUS !!! ( Run A ROM SET )

```
