"""Rebuild, test, rerun every experiment and regenerate every figure of the report.

    uv run analysis/reproduce.py

Works from a fresh clone: it configures and builds the release preset, runs the tests, then
analysis/run_experiments.py with no arguments (every experiment, into data/) and each plot
script (into figures/). It stops at the first step that fails. The timings of P2.5-cost
depend on the machine, so p2_5_cost.png and the numbers printed for it change between runs;
every other figure comes out the same, since all runs are seeded.
"""

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# One per report figure set, in report order. Each reads data/ and writes figures/.
PLOT_SCRIPTS = ["plot_p2_1.py", "plot_p2_2.py", "plot_p2_3.py", "plot_p2_4.py", "plot_p2_5.py"]

STEPS = [
    ["cmake", "--preset", "release"],
    ["cmake", "--build", "--preset", "release"],
    ["ctest", "--preset", "release"],
    [sys.executable, "analysis/run_experiments.py"],
    *[[sys.executable, f"analysis/{script}"] for script in PLOT_SCRIPTS],
]


def main() -> None:
    for command in STEPS:
        print(f"\n>> {' '.join(command)}")
        result = subprocess.run(command, cwd=ROOT)
        if result.returncode != 0:
            sys.exit(f"step failed with exit code {result.returncode}: {' '.join(command)}")
    print("\nevery experiment rerun and every figure regenerated")


if __name__ == "__main__":
    main()
