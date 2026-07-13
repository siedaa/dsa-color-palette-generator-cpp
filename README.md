# Color Palette Generator

An interactive desktop application built with **C++ and SFML** that lets you create, edit, sort, save, and explore color palettes — all through a visually playful interface with a mixing glass animation.

---

## Features

### 1. Splash Screen Animation
- Animated mixing glass fills with colorful drops
- Sound effects on each drop (pitch increases as glass fills)
- Smooth fade-in to welcome text, then click to enter

### 2. Main Menu
Animated navigation bar with 6 sections:
| Button       | Function                                               |
|--------------|--------------------------------------------------------|
| **CREATE**   | Name a new palette and add colors                      |
| **EDIT**     | Load an existing palette by ID/name to modify it       |
| **HISTORY**  | View recently edited palettes (circular queue, max 5)  |
| **EXPLORE**  | Browse 30+ preset color themes with pagination         |
| **MY PALETTES** | View, load, or delete saved palettes (paged view)  |
| **EXIT**     | Close the application                                  |

### 3. Palette Workspace
- **Add Random Color** — picks a random color from the presets
- **Add Hex Color** — type a hex code (e.g. `#FF5733`)
- **Undo / Redo** — custom stack-based undo/redo system
- **Sort By** — Brightness, Hue, or Saturation (Merge Sort algorithm)
- **Color Grid** — displays all colors with name + hex code
- **Click a color swatch** to delete it (with confirmation modal)
- **Save** — persists palette to the user library
- **Ctrl+V / Right-Click Paste** — paste hex codes or names

### 4. Preset Explorer (Explore)
- 30 randomly generated color themes
- Pagination (4 per page)
- Click any color swatch to select it
- **Add to Palette** — create a new palette or add to an existing one
- **Copy Hex** — copies the hex code to clipboard
- **Star / Unstar** favorites, toggle "Favorites Only" view

### 5. My Palettes (Library)
- All saved palettes displayed in a paged grid
- Click a palette card to load it into the workspace
- Delete palettes with a confirmation dialog

### 6. Color Engine
- **RGB → Hex** conversion
- **HSL** calculation (Hue, Saturation, Lightness)
- **Color name matching** — finds the closest named color from a database of 37 colors using nearest-neighbor (Euclidean distance)
- **Brightness** calculated as `(r + g + b) / 3`

---

## Data Structures Used

| Structure | Purpose |
|-----------|---------|
| **Fixed-size Arrays** | Palette colors (`LogicColor[32]`), library entries (`HistoryEntry[100]`), presets (`Preset[32]`) — replaces `std::vector` |
| **Custom Stack (Undo/Redo)** | Two fixed-size stacks (`Action[100]`) for tracking palette edits, with snapshot support for sort operations |
| **Circular Queue** | `RecentQueue` stores the last 5 palette edits using a ring buffer |
| **Merge Sort** | Sorts palette colors by brightness, hue, or saturation using recursive merge sort |
| **Linear Search** | Finds the closest named color by iterating through all 37 entries |
| **Linked List-like shift** | Array element shifting for insertion/deletion without `std::vector` |

---

## Controls

| Input | Action |
|-------|--------|
| **Left Click** | Select / interact |
| **Right Click** | Paste into active input field |
| **Ctrl+V** | Paste into active input field |
| **Enter** | Confirm hex input or modal action |
| **Escape** | Close current modal / view |
| **Backspace** | Delete character in input |

---

## How to Run

### Prerequisites
- **SFML 2.x** libraries (Graphics, Audio, Network, System, Window)
- A C++ compiler with SFML support (MinGW / GCC / MSVC)

### Build & Run

```bash
# Clone the repository
git clone <repo-url>
cd "color palette"

# Compile
g++ -Isrc/include -c main.cpp
g++ main.o -o sfml-app -Lsrc/lib -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio

# Or simply:
make

# Run
./sfml-app        # Linux/Mac
sfml-app.exe      # Windows
```

> **Note:** Precompiled SFML static libraries (`.a` files) are not included in the repository. You must have SFML installed on your system, or place the appropriate `.a` / `.lib` files in `src/lib/` and headers in `src/include/SFML/`.

### Required Files (included in repo)
```
main.cpp              — Source code
MakeFile              — Build instructions
background.jpg        — Background image
arial.ttf             — Font file
Sounds/*.wav          — Sound effects (click, pop, select, save, delete)
Video/ColorPalatte.mp4 — Demo video (optional)
src/include/SFML/     — SFML header files
```

---

## Team Members

- **Syeda Maha Fatima**
- **Iqra**
- **Fabiha**

## Course

**Data Structures & Algorithms**
