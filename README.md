<div align="center">
  <img src="docs/shinsou_banner.png" alt="Shinsou Chess Banner" width="100%" />

  <h1>Shinsou Chess Engine (深層)</h1>
  <p>
    <strong>"A deeper layer"</strong> — a ~2300–2500 Elo C11 chess engine compiled to WebAssembly with Emscripten, running locally in a browser Web Worker with a React + Vite frontend.
  </p>

  <p>
    <a href="https://en.cppreference.com/w/c/11"><img src="https://img.shields.io/badge/C-C11-00599C?style=for-the-badge&logo=c&logoColor=white" alt="C11" /></a>
    <a href="https://webassembly.org/"><img src="https://img.shields.io/badge/WebAssembly-654FF0?style=for-the-badge&logo=webassembly&logoColor=white" alt="WebAssembly" /></a>
    <a href="https://emscripten.org/"><img src="https://img.shields.io/badge/Emscripten-WASM-3E3E3E?style=for-the-badge&logo=llvm&logoColor=white" alt="Emscripten" /></a>
    <a href="https://react.dev/"><img src="https://img.shields.io/badge/React-19-61DAFB?style=for-the-badge&logo=react&logoColor=black" alt="React 19" /></a>
    <a href="https://vite.dev/"><img src="https://img.shields.io/badge/Vite-8-646CFF?style=for-the-badge&logo=vite&logoColor=white" alt="Vite 8" /></a>
    <a href="https://github.com/jhlywa/chess.js"><img src="https://img.shields.io/badge/chess.js-1.4-222222?style=for-the-badge" alt="chess.js" /></a>
    <a href="./LICENSE"><img src="https://img.shields.io/badge/License-MIT-green?style=for-the-badge" alt="MIT License" /></a>
    <a href="https://github.com/Mayankrana11"><img src="https://img.shields.io/badge/GitHub-Mayankrana11-181717?style=for-the-badge&logo=github&logoColor=white" alt="GitHub" /></a>
  </p>
</div>

---

**Shinsou** (*"a deeper layer"*) is a chess engine and interactive web application built from first principles with a focus on correctness, testability, and clean architecture.

The project pairs a high-performance C11 chess engine (~2300–2500 Elo) with a React + Vite frontend. The C engine is compiled to WebAssembly (WASM) via Emscripten and runs locally in the browser inside a dedicated Web Worker.

---

## Key Features

### C Engine (`chess-engine/engine-c/`)
- **Board & Attacks**: Bitboard + 2D board representation with full game state (side to move, castling rights, en passant, halfmove/fullmove clocks, king squares), bitboard `isSquareAttacked()`, `attackersTo()`, precomputed pawn/knight/king tables, and classical ray-based sliding attack lookups.
- **Move Generation**: Pseudo-legal, capture-only (`generateCaptures`), and legal move generation with full special-rule handling (castling, en passant, promotions) verified via Perft, plus UCI notation serialization/parsing (`notation.c`).
- **Search Pipeline**:
  - Time-managed Iterative Deepening (`searchPosition`) reaching **depth 12–18 in ~1 second** (~1.35M NPS native, depth 12–13 in WASM).
  - Negamax Alpha-Beta with **Aspiration Windows** and **Principal Variation Search (PVS)**.
  - **Check Extensions**, **Repetition** & **50-move draw detection**, and **Mate-Distance Pruning**.
  - **Adaptive Null-Move Pruning** (`R = 3 + depth / 4` with non-pawn-material zugzwang guard), **Reverse Futility Pruning (RFP)**, **Late Move Pruning (LMP)**, and **logarithmic Late Move Reductions (LMR)**.
  - In-check-aware **Quiescence Search** with delta pruning and **Static Exchange Evaluation (SEE)** pruning.
- **Move Ordering**: TT/PV move priority, queen promotions, MVV-LVA + SEE good/bad capture separation, 2-slot FIFO killer moves, and depth² history heuristic with incremental selection sort.
- **Transposition Table & Hashing**: Compact **24-byte** packed TT entries (2²⁰ slots, ~24 MB) with generation aging, mate-score ply normalization, and deterministic 64-bit **SplitMix64** Zobrist hashing.
- **Tapered Evaluation**: Middlegame/endgame tapered evaluation using the public **PeSTO** piece values and piece-square tables, plus passed/isolated/doubled pawns, safe piece mobility, open/semi-open rook files, bishop pair bonus, king safety (pawn shield & king-zone attacks), tempo, insufficient-material/draw scaling, and mop-up endgame evaluation.

### Frontend (`frontend/`)
- **Non-Blocking Web Worker + WASM Bridge**: Executes `search_position(startFen, moves, timeMs, maxDepth)` off the main thread in `engineWorker.js` so deep searches never freeze the UI and full game history is replayed for repetition detection and promotion handling.
- **Interactive UI**: Built with React 19, Vite 8, and `chess.js`—featuring side selection, manual White opening move option when playing Black, board flipping, captured-piece counters & material advantage (`PlayerBar`), move-history timeback viewer (`MoveViewer`), and PGN export.
- **Configurable Think Time**: Defaults to **1500 ms/move** via `ENGINE_THINK_TIME_MS` in `frontend/src/engine/EngineBridge.js`.

---

## Project Structure

```text
shinsou-chess/
├── chess-engine/
│   └── engine-c/                   # Standalone C11 chess engine
│       ├── board/
│       │   ├── board.{c,h}         # Board state, bitboards, make/undo, attacks, SplitMix64 Zobrist
│       │   └── notation.{c,h}      # UCI move formatting & parsing (moveToUCI, parseUCIMove)
│       ├── movegen/
│       │   ├── attacks.{c,h}       # Precomputed pawn/knight/king & classical ray attack tables
│       │   └── movegen.{c,h}       # Pseudo-legal, capture-only, tactical & legal move generators
│       ├── engine/
│       │   ├── eval.{c,h}          # Tapered PeSTO evaluation, pawn structure, mobility, king safety
│       │   ├── ordering.{c,h}      # TT, MVV-LVA, killers, history, incremental selection sort
│       │   ├── see.{c,h}           # Static Exchange Evaluation (SEE)
│       │   ├── search.{c,h}        # Perft, Negamax PVS/NMP/RFP/LMP/LMR, quiescence, time control
│       │   └── tt.{c,h}            # 24-byte packed Transposition Table with generation aging
│       ├── fen/
│       │   └── fen.{c,h}           # 6-field FEN parser and serializer
│       ├── utils/
│       │   ├── bitboard.h          # Inline bitboard helpers (lsb, msb, pop_count, bit ops)
│       │   ├── constants.h         # Piece, side, castling, and rank constants
│       │   └── types.h             # Move, packed 16-bit move helper, and Position structs
│       ├── tests/
│       │   ├── test_eval.c         # Evaluation, mirror-symmetry, and passed-pawn tests
│       │   ├── test_fen.c          # FEN parse/generate round-trip tests
│       │   ├── test_ordering.c     # Move ordering, Perft, and search ordering tests
│       │   ├── test_search.c       # SEE, repetition, mate, hash/bitboard consistency & capture tests
│       │   └── Makefile            # Standalone FEN test Makefile
│       ├── bench.c                 # Fixed-depth, 1s depth/NPS, and WAC tactics benchmark suite
│       ├── main.c                  # Rule & Perft verification suite
│       ├── wasm_bridge.c           # Emscripten exports (search_position, get_best_move)
│       └── Makefile                # Native (-O2), unit test, benchmark, and WASM build targets
├── emsdk/                          # Local Emscripten SDK installation (gitignored)
├── frontend/                       # React 19 + Vite 8 web application
│   ├── public/
│   │   ├── engine/
│   │   │   ├── engine.js           # Emscripten modularized JS glue (generated by `make wasm`)
│   │   │   ├── engine.wasm         # Compiled C engine WASM binary (generated by `make wasm`)
│   │   │   └── engineWorker.js     # Dedicated Web Worker hosting the WASM engine
│   │   └── pieces/                 # SVG chess piece assets (wP..wK, bP..bK)
│   └── src/
│       ├── components/
│       │   ├── ChessBoard.jsx      # Interactive board, game loop, history & PGN export
│       │   ├── MoveViewer.jsx      # Move list, ply timeback viewer, PGN copy button
│       │   ├── PlayerBar.jsx       # Player info, thinking indicator, captured pieces & advantage
│       │   ├── Square.jsx          # Board square with selection & valid-move highlights
│       │   └── Piece.jsx           # Piece SVG renderer
│       ├── engine/
│       │   ├── EngineBridge.js     # Async Web Worker bridge & ENGINE_THINK_TIME_MS config
│       │   └── GameController.js   # Engine turn controller helper
│       ├── styles/
│       │   └── board.css           # Board layout and theme styles
│       ├── App.jsx                 # Application entry view
│       └── main.jsx                # React root mount
├── docs/
│   └── shinsou_banner.png          # Project banner image
├── DESIGN.md                       # Completed phases and architecture roadmap
├── LICENSE                         # MIT License
└── README.md                       # Project overview and usage instructions
```

---

## Running Instructions

### 1. Run the Frontend (Prebuilt WASM Included)
The compiled WASM binaries are already in `frontend/public/engine/`, so you can launch the web app directly:
```bash
cd frontend
npm install
npm run dev
```
Open `http://localhost:5173` in your browser. To adjust how long the engine thinks per move, edit `ENGINE_THINK_TIME_MS` (default `1500` ms) in `frontend/src/engine/EngineBridge.js`.

### 2. Run Native C Tests & Benchmarks
From `chess-engine/engine-c/`:
```bash
# Build and run the Perft & special-rules test suite
make
./shinsou.exe

# Run unit test suites
make run_eval
make run_search
make run_ordering
cd tests && make test && cd ..

# Run fixed-depth, 1s depth/NPS, and WAC tactics benchmark
make run_bench
```

### 3. Rebuild the WASM Engine (After C Engine Changes)
If you modify any C files in `chess-engine/engine-c/`, activate Emscripten and run `make wasm`:
```bash
# Configure Emscripten in your current terminal
cd emsdk
# Windows (PowerShell):
.\emsdk_env.ps1
# Linux/Mac:
source ./emsdk_env.sh

# Compile C engine to frontend/public/engine/engine.{js,wasm}
cd ../chess-engine/engine-c
make wasm
```

---

## License

This project is licensed under the **MIT License** — see the [LICENSE](./LICENSE) file for details.  
Copyright © 2026 [Mayank Rana](https://github.com/Mayankrana11).
