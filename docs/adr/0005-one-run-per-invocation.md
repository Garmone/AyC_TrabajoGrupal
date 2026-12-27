# ADR-0005: One run per invocation, experiments as Python run lists

- **Status:** Accepted (2026-12-28)
- **Date:** 2026-12-16

## Context

Each experiment in sections 1.3 and 2.4 of the assignment is a set of runs: P1.3 changes λ and then Δx, P1.5 doubles α or L, P2.4 uses several matrix seeds, P2.5 sweeps n = m. The teacher must be able to rerun every experiment, and at the defence they can ask for a different parameter, initial condition, boundary condition or method on the spot. That has to take a command, not a code change and a rebuild.

Both executables currently take only positional arguments (an output folder, and for `agents` a seed) and run the reference configuration. Writing every time step is not an option: Problem 1 near steady state is about 1.4 × 10⁵ steps of 241 nodes, and more after refining Δx or doubling L.

## Decision

**Each executable does exactly one run per invocation.** Every field of `Params` can be set with a flag of the same name, written `--name value` (for example `--lambda 0.6`, `--k_x 20`, `--boundary absorbing`). Seeds are flags too: `--seed` for Problem 2's agents and `--matrix_seed` for its matrices ([ADR-0004](0004-separate-agent-and-matrix-seeds.md)), and `--out` names the run directory. Unknown flags and malformed values stop the program with an error, and `--help` lists every flag with its default. The parser is a small header, `src/common/args.hpp`, tested in `test_common.cpp`.

**An experiment is a list of runs in Python.** `analysis/run_experiments.py` defines each experiment (P1.1 … P2.5) as a list of named flag sets, calls the executable once per run and writes into `data/<experiment>/<run>/`. Running `uv run analysis/run_experiments.py P1.3` reruns one experiment. With no arguments it reruns all of them. Plot scripts only read `data/` and write `figures/`.

**Every run directory has the same two key–value files**, plus data files that depend on the problem:

| File | Columns | Contents |
|---|---|---|
| `params.csv` | `key,value` | Every parameter actually used, seeds included, written before the run starts |
| `summary.csv` | `key,value` | `status` (`ok` or `aborted`), `reason`, `steps`, `t_final`, `wall_seconds`, `compiler`, and the problem-specific results below. Written at the end |

If `summary.csv` is missing, the run crashed.

Problem 1 (`diffusion`):

| File | Columns | Written |
|---|---|---|
| `profiles.csv` | `t,x,u` | At each time in `--save_times` (a list, e.g. `0,10,100,1000`) |
| `series.csv` | `t,mass,u_min,u_max,max_rel_dev` | Every `--series_every` time units |
| `probes.csv` | `t,x,u` | At each point in `--probes`, every `--series_every` |

Extra flags: `--t_end`, `--initial pulse|file`, `--pulse_height`, `--pulse_half_width`, `--initial_file` (a CSV with columns `x,u`). `max_rel_dev` is the maximum of |u − ū_h| / ū_h, used for P1.5. Summary adds `mass_initial`, `mass_final`.

Problem 2 (`agents`):

| File | Columns | Written |
|---|---|---|
| `series.csv` | `t,set,mean,sd,min,max,negatives` | Every `--series_every` time units, one row per set |
| `trajectories.csv` | `t,set,agent,production` | For the agents in `--track` (default: 0–4 of each set), every `--series_every` |
| `initial.csv` | `set,agent,r,production` | Before the run: rates and initial productions, which the exact logistic solution in P2.1 needs |
| `final.csv` | `set,agent,r,production` | At the end, the same layout as `initial.csv` |
| `degrees.csv` | `set,agent,same_set,other_set` | With `--interaction contacts` only: each agent's number of contacts within its set (row of A or B) and with the other set (row or column of D), to relate heterogeneity to the contact structure (P2.4) |

Extra flags: `--interaction global|contacts`, `--competition multiplicative|additive`, `--normalise true|false`, `--initial_file` (a CSV in the `final.csv` layout). Summary adds `first_negative_t`, `min_production`.

Shared conventions:

- Times in `--save_times` and `--series_every` are targets. A row is written at the first step with t ≥ the target, and the actual t is written, so any Δt works.
- `--series_every 0` turns off `series.csv`, `trajectories.csv` and `probes.csv`. The timing runs in P2.5 use it, so `wall_seconds` measures only the step loop. Matrix generation is never timed.
- Long ("tidy") format everywhere, so every file loads with `pandas.read_csv` without reshaping.
- `run_experiments.py` writes `data/<experiment>/machine.csv` (CPU, cores, memory, OS), since the report must state the hardware behind every timing.
- A run that blows up (non-finite values, or values above the abort threshold) is a valid result, not a program error: it stops, writes `summary.csv` with `status=aborted` and the step and reason, and exits with 0. Exit code 1 means a usage or I/O error.

## Alternatives considered

- **Experiments built into the C++ (`diffusion p1.3`):** every sweep is fixed in compiled code, so a "what if" at the defence means editing C++ and rebuilding. It also mixes experiment design into the simulation code, which CLAUDE.md keeps separate.
- **Config files (JSON or TOML):** need a parser (a dependency) or a hand-written format, and are slower to change on the spot than a flag.
- **Positional arguments:** unreadable with the more than fifteen parameters Problem 2 has, and easy to get in the wrong order.
- **A shell or PowerShell driver:** the team works on both Windows and Unix. Python is already set up through uv and runs the same everywhere.
- **Metadata as `#` comment lines at the top of each data CSV:** pandas can skip them, but every file then carries a copy, and finding a parameter means parsing comments. One `params.csv` is easier to read and to compare between runs.
- **Writing every step:** files grow to millions of rows for no benefit. The physics changes on time scales far above Δt.

## Consequences

- At the defence, any change is one command: `./build/release/diffusion --boundary absorbing --lambda 0.45 --out data/defence/try1`. The same plot scripts work on its output.
- The M4 "rerun everything" script is `run_experiments.py` followed by the plot scripts, and the run lists in it document exactly what each figure comes from.
- `params.csv` makes every figure traceable to its parameters and seeds, as the report requires.
- Every new field in `Params` needs a matching flag. The `--help` output and the unknown-flag error make a missing one show up straight away.
- `final.csv` in Problem 2 has the same layout as `--initial_file`, so a run can continue from where another stopped.
- Both `main.cpp` files and the existing `analysis/plot_initial.py` must change to this layout.
- P1.5's `max_rel_dev` is measured against ū_h, which is only meaningful with insulated ends. With absorbing ends it is still written but should not be read as homogenisation (the open question in [PRD-0001](../prd/0001-diffusion.md#open-questions)).
