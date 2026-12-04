# CS213 Board Game Suite — Modular OOP C++ Framework

A modular, extensible C++ board game suite developed for **CS213: Object-Oriented Programming** (Faculty of Computing and Artificial Intelligence, Cairo University)[cite: 1, 3]. Built strictly around the **Open/Closed Principle (OCP)**, all 11 games extend the core `bgf` (`BoardGame_Framework.h`) abstractions without modifying a single line of the base framework[cite: 3, 4].

## Architecture & OOP Highlights
* **Decoupled Design:** Clean separation between game rules (`Board<T>`), player strategies (`Player<T>`), presentation (`UI<T>` / `ConsoleUI<T>`), and turn management (`GameEngine<T>`)[cite: 3, 4].
* **Modern C++:** Uses class templates, smart pointers (`std::shared_ptr`, `std::unique_ptr`), `std::optional`, and STL containers[cite: 3].
* **Dual Execution Modes:** Runs both as a unified Console (CLI) application and an event-driven native Windows Desktop GUI without altering game logic[cite: 3, 5].
* **Game AI:** Features Minimax / Backtracking AI opponents operating on cloned board states (`clone()` / `undo_move()`)[cite: 3, 4].

## Implemented Games

### Individual Variants (8 Games)
1. **SUS** — 3×3 grid sequence-scoring game (`S-U-S`)[cite: 7]
2. **Four-in-a-Row** — 6×7 gravity-drop grid variant[cite: 7]
3. **5×5 Tic-Tac-Toe** — 24-move three-in-a-row score battle[cite: 8]
4. **Word Tic-Tac-Toe** — 3×3 valid three-letter word formation using `dic.txt`[cite: 8]
5. **Misère Tic-Tac-Toe** — Inverse 3×3 rules (three-in-a-row loses)[cite: 9]
6. **Diamond Tic-Tac-Toe** — 5×5 diamond grid requiring simultaneous lines of 3 and 4[cite: 9]
7. **4×4 Tic-Tac-Toe** — Token-sliding variant with orthogonal movement[cite: 10]
8. **Pyramid Tic-Tac-Toe** — 3-tier pyramid board (1-3-5 layout)[cite: 10]

### Group Variants (3 Selected from #9–#13)
* *(Update this list with your team's 3 chosen games: Numerical, Obstacles, Infinity, Ultimate, or Memory Tic-Tac-Toe)*[cite: 6]

## Build & Run
* **Console Version:** Open the Visual Studio Console solution, include all source files **except** `XO-Windows.cpp` (or GUI entry points), build, and run[cite: 3].
* **Windows GUI Version (Bonus):** Open the Windows Desktop project, exclude `main.cpp`, include the Win32 GUI entry point, build, and run[cite: 3, 6].

## Team & Academic Integrity
* **Course:** CS213 – Programming II (2026–2027, First Semester)[cite: 1]
* **Instructor:** Dr. Mohammad El-Ramly[cite: 1]
* *Note: This repository is kept **private** in compliance with FCAI-CU academic integrity guidelines[cite: 3].*
