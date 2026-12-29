# Tic-Tac-Toe Master (C++ / OpenGL)

A feature-rich desktop game built with **C++** and **OpenGL (GLUT)** for the Computer Graphics course at **The Egyptian E-Learning University (EELU)**. It combines 2D and 3D interactive rendering with four configurable AI engines, live decision heat maps, and an automated 100-game AI-vs-AI benchmark arena[cite: 1, 2, 4].

## Key Features
* **4 Board Modes:** 3×3 (3-in-a-row), 4×4 (4-in-a-row), 5×5 (4-in-a-row), and **81-cell Ultimate Tic-Tac-Toe** with active sub-board highlighting[cite: 1, 4].
* **Dual 2D & 3D Views:** Toggle seamlessly (`V` key or HUD button) between a 2D orthogonal canvas (`gluOrtho2D`) and a 3D perspective view (`gluPerspective`, `GL_LIGHT0`, smooth shading, spinning winning marks)[cite: 1, 5, 9].
* **2D & 3D Mouse Picking:** Full ray-casting mouse picking in 3D mode using `gluUnProject` intersected with the board plane (`z = 0`)[cite: 1, 10].
* **4 Selectable AI Engines (independent for X and O):**
  * `Random`
  * `Win/Block` (tactical 1-ply win/block including Ultimate sub-boards)
  * `Minimax` (Negamax, Alpha-Beta pruning, Iterative Deepening, and 64-bit Zobrist Transposition Table)
  * `MCTS` (Monte Carlo Tree Search with UCT selection)[cite: 1, 11]
* **Explainable AI Panel:** Real-time search statistics (`Nodes`, `Depth`, `Time`) and a signed log-scaled color heat map over candidate moves[cite: 1, 12].
* **100-Game AI-vs-AI Arena:** Automated benchmarking between any two AI engines (`A` key)[cite: 1, 12].
* **Quality of Life:** Undo/Redo (`U`/`Y`) with score synchronization, Save/Replay to `game.txt` (`F`/`G`), and persistent best streak tracking in `best.txt`[cite: 1, 11].

## Controls
| Input | Function |
| :--- | :--- |
| **Left Click / Keys `1–9`** | Place a mark (supports 2D & 3D clicking; 2-key entry for 4×4, 5×5, Ultimate free turns) |
| **`M` / `B` / `S`** | Toggle Mode (vs AI / 2P), cycle Board, switch Starter |
| **`L` / `E`** | Cycle O AI / X AI engine |
| **`V`** | Toggle 2D / 3D View |
| **`A`** | Start 100-game AI-vs-AI Arena |
| **`U` / `Y`** | Undo / Redo move |
| **`F` / `G`** | Save / Replay `game.txt` |
| **`P` / `R` / `ESC`** | Pause / Restart / Exit[cite: 12] |

## Build & Run
* Requires Windows with MSVC (Visual Studio) and GLUT (`opengl32.lib`, `glu32.lib`, `glut32.lib`)[cite: 4].
* Compile `TicTacToeMaster_FINAL.cpp` directly with the linked OpenGL/GLUT libraries[cite: 4].


## Team & Supervision
* **Supervision:** Prof. Yasmine Mahmoud & Eng. Mina Nagy Sorial
* **Team:** Bevnoty Mamdouh Beshay, Mohamed Ahmed Mohamed Ahmed Taha Smaha, Andrew Ashraf Ibrahim, Amr Danny Aly, Mohamed Mostafa Mohamed Mostafa Elshamy.
