# SnapMD

**SnapMD** is a modular C++17 CLI tool for automating and organizing **LAMMPS** molecular dynamics workflows. It provides workspace initialization, project scaffolding, immutable run snapshotting, template pre-processing, MPI/GPU execution management, output scanning, and automated or custom plotting.

> **Beta Release Notice:** SnapMD is currently in beta. CLI flags, YAML schema details, and generated plotting scripts may evolve in upcoming releases.

---

## Features

- **Workspace & Run Management:** Strict one-time `init` guard, `.snapmd/runs/run_XXX` snapshot isolation, `list`/`ls`, `rerun`, and `restore`/`checkout`.
- **Project Scaffolding:** `create` generates a project directory and a starter LAMMPS input script (`in.lj_sample`).
- **Hardware & Execution Control:** YAML-backed configuration (`snapmd.yml`) with CLI overrides for MPI ranks (`--np`), CPU/GPU backend (`--backend`, `--gpu`, `--cpu`), neighbor list flags (`--neigh`), and custom LAMMPS binaries (`--lmp`) with tilde (`~`) expansion.
- **Output Scanning & Plotting:** `OutputScanner` detects `units` and output directives (`fix ave/time`, `fix ave/chunk`, `dump`, `fix print`); `PlotGenerator` generates per-output Python scripts under `<run_dir>/plots/`, and `snapmd plot` executes them sequentially—or runs a user-supplied script directory via `--scripts <dir>`.

---

## Architecture

| Component | Responsibility |
| --- | --- |
| `CLIParser` | Parses commands, positional args, global flags, and option validation |
| `Router` | Dispatches commands and enforces workspace/precondition guards |
| `Commands` | Thin command handlers (`init`, `create`, `run`, `rerun`, `plot`, `list`, `restore`, `help`) |
| `ConfigLoader` / `SnapMDConfig` | Loads and validates `snapmd.yml` (`hardware`, `logging`, optional analysis settings) |
| `HardwareConfig` | Stores compute settings, expands `~`, and builds execution commands |
| `InputPreprocessor` | Renders `{{VAR}}` templates prior to snapshot creation |
| `WorkspaceManager` | Manages `.snapmd/runs`, snapshots, run lookup, and restoration |
| `Executor` | Runs LAMMPS and Python plotting processes in target working directories |
| `OutputScanner` | Scans LAMMPS scripts for `units` and output specifications |
| `PlotGenerator` | Emits per-output Python plotting scripts into `<run_dir>/plots/` |
| `Logger` | Centralized leveled console logging (`raw()` for unprefixed help output) |

---

## Prerequisites

- **C++17** compiler (GCC / Clang / MSVC) and **CMake** (3.16+ recommended)
- **LAMMPS** binary (`lmp`) and optional MPI launcher (`mpirun` / `prterun`)
- **Python 3** with `numpy` and `matplotlib` (for auto-generated plots)

---

## Building from Source

```bash
git clone <your-repo-url> SnapMD
cd SnapMD
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build