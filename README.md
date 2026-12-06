# bot_chess

A C-based chess engine with a simple command-line interface.

## Features

- Bitboard representation for efficient move generation
- Alpha-beta search with multithreading
- Basic position evaluation (material + center control)
- FEN parsing for position setup
- Interactive play against the engine

## Building

```bash
mkdir build && cd build
cmake ..
make
```

## Running

```bash
./chessBot
```

Enter moves in algebraic notation (e.g., `e2-e4`).

## Project Structure

```
src/
├── bitBoard/    # Bitboard operations and FEN parsing
├── bot/         # Search and evaluation
├── game/        # Game state and FEN handling
├── move/        # Move generation and execution
├── piece/       # Piece definitions
└── utils/       # Vector and display utilities
tests/           # Unit tests (Criterion)
```

## Dependencies

- C99 compiler
- CMake 3.10+
- Criterion (for tests)
- pthreads (for multithreaded search)