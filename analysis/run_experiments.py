"""Run the experiments of the assignment. Each experiment is a list of runs of one executable.

    uv run analysis/run_experiments.py P2.1     # one experiment
    uv run analysis/run_experiments.py          # all of them

Every run writes to data/<experiment>/<run>/ (ADR-0005). Build the executables first:
cmake --preset release && cmake --build --preset release
"""

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build" / "release"
DATA = ROOT / "data"

SEED = 2026  # agent seed shared by every Problem 2 run unless the experiment varies it

Run = tuple[str, dict[str, object]]  # run name, flags


def p2_1() -> list[Run]:
    """Euler vs the exact logistic solution (no interactions), then the reference model,
    each with dt = 0.05 and 0.025 on the same agents."""
    no_interactions = {"s_x": 0, "s_y": 0, "c_x": 0, "c_y": 0}
    runs: list[Run] = []
    for dt in (0.05, 0.025):
        common = {"seed": SEED, "dt": dt, "series_every": 1, "track": "all"}
        runs.append((f"logistic_dt{dt}", {**common, **no_interactions}))
        runs.append((f"reference_dt{dt}", common))
    return runs


MATRIX_SEEDS = (1, 2, 3)  # independent contact matrices for the same agents (ADR-0004)


def p2_4() -> list[Run]:
    """Global model vs contact matrices with p = 0.3 (three independent matrices) and
    p = 1, which must reproduce the global model up to rounding. Same agents in every run."""
    common = {"seed": SEED, "series_every": 1, "track": "all"}
    contacts = {**common, "interaction": "contacts"}
    runs: list[Run] = [("global", common)]
    for matrix_seed in MATRIX_SEEDS:
        runs.append(
            (f"p0.3_matrix{matrix_seed}", {**contacts, "p": 0.3, "matrix_seed": matrix_seed})
        )
    runs.append(("p1", {**contacts, "p": 1, "matrix_seed": MATRIX_SEEDS[0]}))
    return runs


# Experiment name -> (executable, runs).
EXPERIMENTS: dict[str, tuple[str, list[Run]]] = {
    "P2.1": ("agents", p2_1()),
    "P2.4": ("agents", p2_4()),
}


def run_experiment(name: str) -> None:
    executable, runs = EXPERIMENTS[name]
    program = BUILD / (executable + (".exe" if sys.platform == "win32" else ""))
    if not program.exists():
        sys.exit(f"{program} not found: build the project first")
    for run_name, flags in runs:
        out = DATA / name / run_name
        command = [str(program)]
        for flag, value in flags.items():
            command += [f"--{flag}", str(value)]
        command += ["--out", str(out)]
        print(" ".join(command[1:]))
        subprocess.run(command, check=True)


def main() -> None:
    names = sys.argv[1:] or list(EXPERIMENTS)
    unknown = [n for n in names if n not in EXPERIMENTS]
    if unknown:
        sys.exit(f"unknown experiment(s) {unknown}; known: {list(EXPERIMENTS)}")
    for name in names:
        print(f"== {name}")
        run_experiment(name)


if __name__ == "__main__":
    main()
