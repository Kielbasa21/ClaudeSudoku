ClaudeSudoku
===========

A minimal C++ desktop Sudoku with GUI using SFML.

Features:
- Clickable 9x9 grid
- Enter numbers with keyboard (1-9 or numpad)
- Toggle note/pencil mode with `Tab` and enter small notes
- `N` generates a new solvable puzzle
- `Backspace`/`Delete` clears selected cell

Build (Windows, using CMake):
1. Install SFML (recommended via vcpkg or from https://www.sfml-dev.org/).
2. Place a TTF font at `assets/embedded_font.ttf` (or change `main.cpp` to point to another font path).

Example using vcpkg + CMake (PowerShell):

```powershell
# from repository root
mkdir build; cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build . --config Release
```

Run `bin\sudoku.exe` (or `build\sudoku.exe`).

Notes:
- The generator builds a full board and removes numbers while trying to keep solutions unique (may be slow for many puzzles).
- You must provide a TTF font at `assets/embedded_font.ttf` for rendering.

Enjoy! Suggestions or improvements welcome.
