# Shinsou Chess Engine

Shinsou means "a deeper layer" in Japanese. This project builds a chess engine from first principles with a focus on correctness, testability, and clean architecture.

The project consists of a high-performance chess engine written in C and a modern React frontend. The C engine is compiled to WebAssembly (WASM) using Emscripten, allowing the engine to run directly in the browser.

### C Engine Implementation
The C engine implements:
- Bitboard + 2D board representation with full game state (side to move, castling rights, en passant, halfmove clock, fullmove number, king positions) and bitboard ray-based attack / check detection.
- Pseudo-legal, capture-only, and legal move generation with full check detection and special rules (castling, en passant, promotion).
- Time-limited Iterative Deepening search pipeline featuring Negamax, Alpha-Beta pruning, Aspiration Windows, Principal Variation Search (PVS), adaptive Null-Move Pruning (NMP), Reverse Futility Pruning (RFP), Late Move Pruning (LMP), logarithmic Late Move Reductions (LMR), check extensions, repetition/50-move draw detection, and in-check-aware Quiescence Search with delta & SEE pruning.
- Move ordering using TT move priority, MVV-LVA + Static Exchange Evaluation (SEE), Killer moves, and History heuristics.
- Compact 24-byte Transposition Table (TT) with generation aging, mate-distance ply adjustment, and deterministic 64-bit SplitMix64 Zobrist hashing.
- Tapered middlegame/endgame evaluation using PeSTO piece-square tables, pawn structure (passed, isolated, doubled), piece mobility, rook open/semi-open files, king safety, tempo, and endgame scaling/mop-up rules.

### Frontend Implementation
The frontend is a React application that provides a professional chess interface:
- Web Worker + WASM Bridge: Runs the Emscripten WASM engine off the main thread (`engineWorker.js`) via `search_position(startFen, moves, timeMs, maxDepth)` so deep time-based searches never freeze the UI and full game history is preserved for repetition detection.
- Game Logic: Integrated with `chess.js` for move validation, promotion handling, move-history viewing, and PGN export.
- User Experience: Supports color selection, board flipping, game restarts, and responsive time-managed engine replies (default 1500 ms per move).

## Project Structure

```
shinsou-chess/
├── chess-engine/
│   └── engine-c/           # C Source code and build files
│       ├── board/          # Board representation and state
│       ├── movegen/        # Move generation logic
│       ├── engine/         # Search and evaluation
│       ├── fen/            # FEN parsing and generation
│       ├── tests/          # Test suite
│       ├── utils/          # Constants and types
│       ├── main.c          # Engine entry point
│       └── Makefile        # Build configurations (native and WASM)
├── emsdk/                  # Emscripten SDK (requires download)
├── frontend/               # React frontend
│   ├── public/             # Static assets and WASM binaries
│   │   └── engine/         # Compiled engine.js and engine.wasm
│   └── src/                # React source code
│       ├── components/     # UI components (Board, Square, etc.)
│       ├── engine/         # WASM loader and Engine bridge
│       ├── utils/          # Chess utility functions
│       └── App.jsx         # Main application entry
└── DESIGN.md               # Detailed design phases and principles
```

## Running Instructions

### 1. Setup Emscripten (WASM Compiler)
The engine requires the Emscripten SDK to compile C to WASM.
- Download and install the `emsdk` into the root directory.
- Configure the environment in your terminal:
  ```bash
  cd emsdk
  ./emsdk install latest
  ./emsdk activate latest
  # Windows:
  .\emsdk_env.ps1
  # Linux/Mac:
  source ./emsdk_env.sh
  ```

### 2. Build the WASM Engine
Compile the C code and move the binaries to the frontend public folder:
```bash
cd chess-engine/engine-c
make wasm
```

### 3. Run the Frontend
Launch the React application:
```bash
cd frontend
npm install
npm run dev
```
The application will be available at `http://localhost:5173` by default.
