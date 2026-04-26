# Game Boy Emulator

## Build

Install SDL2 first.

On macOS with Homebrew:

```sh
brew install sdl2
```

Then build:

```sh
make
```

## Run ROM

ROM files are not included in this repository. 
Download legal version of tetris.gb to run on this repo. 

For Tetris:

```sh
build/gameboy tetris.gb --steps 0 --sdl-test-window
```

Click the SDL window once to focus it.

## Controls

```text
Arrow keys  D-pad
Z           A
X           B
Enter       Start
Right Shift Select
Backspace   Select
```

## Sprite Demo

To run the built-in sprite demo:

```sh
build/gameboy tests/blargg/cpu_instrs/source/01-special.gb --steps 5000 --sprite-demo --sdl-test-window
```

To dump the sprite demo framebuffer as text:

```sh
build/gameboy tests/blargg/cpu_instrs/source/01-special.gb --steps 5000 --sprite-demo --dump-frame-ascii /tmp/gameboy_sprite_frame.txt
sed -n '69,84p' /tmp/gameboy_sprite_frame.txt
```

## CPU Test Dashboard

Blargg CPU instruction:

```sh
make run-cpu-instrs-dashboard
```

## Clean

```sh
make clean
```
