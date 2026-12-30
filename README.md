# 🚀 Mini Asteroid Shooter

[![Build](https://github.com/Unmatched-codevibe/MiniGameEngine/actions/workflows/build.yml/badge.svg)](https://github.com/Unmatched-codevibe/MiniGameEngine/actions/workflows/build.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![License: MIT](https://img.shields.io/badge/License-MIT-green)

An asteroid shooter in C++ and SDL2, built on a tiny single-file game engine.

![Gameplay: a ship shooting among asteroids](docs/screenshot.png)

## 🎮 Controls

| Key | Action |
| --- | --- |
| `A` / `D` | Rotate left / right |
| `W` | Thrust |
| `Space` | Shoot |
| `Esc` | Quit |

## 🔧 Build and run

Install SDL2 and SDL2_image. On Ubuntu:

```bash
sudo apt install cmake g++ libsdl2-dev libsdl2-image-dev
```

On macOS: `brew install cmake sdl2 sdl2_image`

Then, from the repository root:

```bash
cmake -S MiniGameEngine -B build
cmake --build build
./build/mini_asteroids
```

## 📁 Layout

```
MiniGameEngine/
├── src/       engine and game
└── assets/    ship, asteroid and background art
```

## 🗺️ Ideas for next steps

- [ ] Score and lives
- [ ] Sound effects
- [ ] Split the engine and game into separate files

## 🎨 Art

The ship, asteroid and background images were generated with Google Gemini.

## 📝 License

[MIT](LICENSE)
