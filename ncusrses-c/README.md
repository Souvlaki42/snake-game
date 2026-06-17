# Snake.h

A classic Snake game implementation in the terminal using C. The snake moves around collecting food to grow longer while avoiding walls and itself.

External libraries used:

- [miniaudio.h](https://github.com/mackron/miniaudio/blob/9634bedb5b5a2ca38c1ee7108a9358a4e233f14d/miniaudio.h)
- [nob.h](https://github.com/tsoding/nob.h/blob/0a08926d8094fc4ae678155c5d73ae21d1f96f3f/nob.h)
- [ncurses](https://invisible-island.net/ncurses)

## Preview

![Preview of the game](../ncurses-cpp/preview.png)

## Features

- Multiple food types with different effects:
  - Normal food (red): Increases score by 1 and grows the snake
  - Poison food (green): Decreases score by 1
  - Multiple points food (yellow): Randomly adds 2-10 points
  - Shrink food (blue): Randomly removes 1 or more segments
- High score tracking (in binary format)
- Multiple control schemes:
  - Arrow keys
  - WASD keys
  - HJKL keys (vim-style)

## TODO

- [ ] Fix flickering
- [x] Fix eat logic
- [x] Fix colors
- [x] Add audio

## Building and Running

Requirements:

- GCC or clang
- ncurses library

```bash
sudo apt install libncurses-dev ncurses-doc
```

To build and run:

```bash
cc -o nob nob.c
./nob
```

## License

This project is licensed under the public domain. Learn more [here](../LICENSE)
[Apple_Crunch_18.wav by Koops](https://freesound.org/s/20281/) -- License: Attribution 4.0
