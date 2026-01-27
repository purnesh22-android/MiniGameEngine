# Mini Asteroid Shooter

A simple asteroid shooter game built in pure C++ using SDL2 and SDL2_image.  
Includes a minimal game engine, player spaceship, asteroid spawning, and shooting mechanics.

## 🚀 Build Instructions

### Dependencies
- SDL2
- SDL2_image

### Build (Linux/macOS)
```bash
g++ -std=c++17 src/mini_asteroid_engine.cpp -lSDL2 -lSDL2_image -O2 -o mini_asteroids
./mini_asteroids
```

### Build (CMake)
```bash
mkdir build && cd build
cmake ..
make
./mini_asteroids
```

## 🎮 Controls
- **A / D** : Rotate left / right  
- **W** : Thrust forward  
- **Space** : Shoot  
- **Esc** : Quit game

## 📁 Assets
All PNG images are stored in the `assets/` folder.

## 📝 License
This project is licensed under the MIT License.
