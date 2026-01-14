# 2048
A small copy of the 2048 game written in C with [raylib](https://github.com/raysan5/raylib).

## Quick build/run

### Windows (Makefile + shipped libs):

Requirements: MinGW (gcc) and `make`.

```powershell
make
.\main.exe
```

### Linux (you must provide raylib):

Install or build raylib, then compile:

```bash
gcc main.c -o main -I include/ -lraylib -lm -lpthread -ldl -lrt -lX11
./main
```

Note: the `Makefile` and `lib/` contain Windows-built raylib binaries; on Linux build/install raylib for your system first.

## Images

![Game window](images/game.png)

## How to play

- Move tiles: `W` `A` `S` `D`
- Restart: `R`
