# Snake Final: AI Snake

A grid-based Snake game written in C++ with [raylib](https://www.raylib.com/), made for the VGP230 Fall 2026 final project.

You play a normal Snake game, but sometimes a special **power-up fruit** appears. Eating it hands control to an **AI** for 10 seconds. The AI uses **Dijkstra's algorithm** to find the cheapest route to a fruit across a grid that has **weighted "hotzones"**, so it will walk around expensive areas instead of going straight through them.

![Gameplay demo: human play, power-up, AI mode with the planned route, then back to the player](gameplay.gif)

*In the GIF: the player eats a power-up, the snake turns teal and the AI takes over (blue dots show its planned route, and the top bar shows the countdown, route cost and steps), then control returns to the player. The red/orange diamonds are the hotzones.*

---

## Features

- Classic Snake: keyboard control, fruit, growth, score, game over and restart.
- **Three grid sizes** that can be switched while playing.
- **Weighted grid with hotzones:** every cell has a traversal cost from 1 to 5, shown with colors, numbers and a legend.
- **Power-up fruit** that starts 10 seconds of AI-controlled play.
- **AI route display:** the planned path is drawn on the grid, with its total cost and number of steps.
- Extra keys for demonstrating the project: pause, show the route in Human mode, and spawn a power-up.

---

## Build and Run

### Requirements
- Windows with a recent **Visual Studio** (C++ desktop development workload). The solution uses the newer `.slnx` format.
- **raylib** (the only external dependency). It must be available to the Visual Studio project, either through the raylib NuGet package or a local raylib install that the project is configured to use.

### Steps
1. Clone or download this repository.
2. Open `Snake2.slnx` in Visual Studio.
3. If Visual Studio says it cannot find `raylib.h`, install raylib for the project (**Project > Manage NuGet Packages**, search for `raylib`).
4. Set the configuration to **Debug** and **x64**.
5. Build with **Ctrl+Shift+B**, then run with **F5**.

---

## Controls

| Key | Action |
|---|---|
| Arrow keys or **W A S D** | Move the snake (Human mode only) |
| **R** | Restart the game |
| **1 / 2 / 3** | Small (12x24), medium (16x32) or large (20x40) grid |
| **SPACE** | Pause or resume |
| **V** | Show the cheapest route in Human mode too |
| **P** | Spawn a power-up now (test key for demonstrations) |

The snake dies if it hits the edge of the grid or its own body. It cannot turn back on itself.

---

## The AI Power-Up

- The game always starts in **Human** mode.
- After a normal (purple) fruit is eaten, there is a 1 in 3 chance that a **blue "AI" power-up** appears, and only one can be on the grid at a time. Fruits never spawn on the snake.
- When the snake eats a power-up, **AI mode starts immediately and lasts 10 seconds**. The timer uses real elapsed time (`GetFrameTime()`), not a frame count.
- While the AI is playing, the keyboard cannot steer the snake. The snake changes color and the top bar shows **Mode: AI** with the remaining seconds.
- The AI keeps collecting fruit, including new ones that appear, until the time runs out.
- Eating another power-up during AI mode **resets the countdown to 10 seconds**.
- When the time is up, control returns to the player. Nothing is reset: the score, snake length and position stay the same.

---

## Weighted Cells and Hotzones

Every cell (`Node`) stores an integer `traversalCost` from 1 to 5. This is real game data used by the pathfinding, not just a color.

- Normal cells cost **1**.
- A **hotzone** is a diamond shape: the center costs **5** and the cost drops by 1 for every step away from the center (for example 1, 2, 3, 4, 5, 4, 3, 2, 1 along a row through the center). Where hotzones overlap, the higher cost is kept.
- The number of hotzones grows with the grid size, and their positions are random in every new game.
- Colors go from pale yellow (2) to deep red (5), the cost number is printed on each hotzone cell, and a legend at the top shows all five levels.
- Hotzone cells are **never walls**. They can always be entered, and in Human mode they have no effect at all on movement, speed or score. Only the AI cares about them.
- When the grid size changes, the grid and hotzones are rebuilt, so the costs and colors always match.

---

## Pathfinding: Dijkstra's Algorithm

### Why Dijkstra
The AI has to find the route with the **lowest total cost**, which is not always the route with the fewest steps. BFS counts steps and ignores costs, and DFS does not guarantee a good route at all. Dijkstra's algorithm is made for graphs with non-negative costs and always finds the cheapest route when one exists. A* would also work, but it needs an extra distance guess that is not necessary here, so Dijkstra was the simpler choice.

### How it works
1. The snake's **head** is the starting cell, with a total cost of 0.
2. The algorithm keeps a list of cells to look at and always takes the one with the **smallest total cost so far**.
3. For each neighbor (up, down, left, right), the new total cost is `current total cost + the neighbor's traversalCost`. If it is cheaper than what the neighbor had, the neighbor saves it and remembers which cell it came from.
4. When the list is empty, every reachable cell knows its cheapest cost from the head.
5. The AI picks the **fruit with the lowest total cost** (when there are two fruits, it goes for the cheaper one).
6. The route is built by following the "came from" links backward from the fruit to the head.

The cost of a step is the cost of the cell being **entered**, so the starting cell is not counted.

### Replanning
The route is **recalculated before every single move**, using the current grid, snake body and fruit. The AI only uses the **first step** of the new route, then plans again. This way it reacts right away when a fruit is eaten or a new one appears.

### Body collisions
Every cell with a snake part (**including the tail**) is marked as blocked, and the search never goes through blocked cells. Only the four straight directions are used, with no diagonals. The cell right behind the head is part of the snake, so the AI can never make an illegal 180-degree turn.

### When there is no path
If the snake's own body cuts off every fruit, the AI does not crash or freeze. It takes any free neighboring cell and plans again on the next step. If there is no free neighbor at all, the normal game over happens.

### Implementation note
To keep the code easy to read, the "cell with the smallest cost" is found by scanning a simple list instead of using a priority queue. This is plenty fast for these grid sizes.

---

## Project Structure

| File | What it contains |
|---|---|
| `main.cpp` | Creates the game and starts it |
| `Node.h` | One grid cell: its cost, color, fruit, and pathfinding data |
| `Snake2.h` | The game class and its settings |
| `Snake2.cpp` | All game logic, split into numbered sections (window, restart, resizing, hotzones, fruit, input, game loop, movement, AI, pathfinding, drawing) |

---

## Known Limitations

- The AI plans routes to fruit, not for long-term survival, so it can eventually trap itself with its own body.
- The edge of the grid is a wall (game over).

---

## Credits

- [raylib](https://www.raylib.com/) by Ramon Santamaria (@raysan5), used for the window, drawing and input. Licensed under the zlib license.
- Dijkstra's algorithm, by Edsger W. Dijkstra.
- Course: VGP230, Fall 2026. The base Snake and grid code comes from the class project.
- AI assistance: Claude (Anthropic) was used to help write and organize the code, which the course policy allows.
- No other third-party assets or code are used. All graphics are drawn in code with raylib.
