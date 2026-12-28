"""Run the experiments of the assignment. Each experiment is a list of runs of one executable.

    uv run analysis/run_experiments.py P2.1     # one experiment
    uv run analysis/run_experiments.py          # all of them

Every run writes to data/<experiment>/<run>/ (ADR-0005), which is emptied first so no file of
an earlier run with other flags is left behind. data/<experiment>/machine.csv
records the hardware the experiment ran on. Build the executables first:
cmake --preset release && cmake --build --preset release

Runs go one after another, never in parallel, so the timings of P2.5 are not disturbed by
other runs. Close heavy programs while P2.5 runs.
"""

import csv
import os
import platform
import shutil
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


def p2_2() -> list[Run]:
    """Global model on the same agents: the reference, no synergy (s = s' = 0) and no
    competition (c = c' = 0), to T = 200. Without synergy the slowest agents relax with a
    time constant of about 60 (H2), so that case is also run to T = 1000 to see how far
    from steady state it still was at T = 200."""
    common = {"seed": SEED, "series_every": 1, "track": "all"}
    no_synergy = {**common, "s_x": 0, "s_y": 0}
    return [
        ("reference", common),
        ("no_synergy", no_synergy),
        ("no_competition", {**common, "c_x": 0, "c_y": 0}),
        ("no_synergy_T1000", {**no_synergy, "t_end": 1000}),
    ]


# Halved from 0.4. The additive x_1 crosses zero near t = 0.02, so only the steps below
# that resolve the crossing; the last three are there to show it converge.
P2_3_STEPS = (0.4, 0.2, 0.1, 0.05, 0.025, 0.0125, 0.00625, 0.003125, 0.0015625, 0.00078125)


def p2_3() -> list[Run]:
    """Positivity, with the simple configuration of H3: n = m = 2, no synergy, c = c' = 1,
    x(0) = y(0) = (0.1, 5). Multiplicative and additive competition, each with dt halved from
    0.4 down to 0.00078125, sampled every step. A negative that disappears as dt shrinks comes
    from the method; one whose crossing time converges comes from the model. T = 4 is a whole
    number of steps for every dt."""
    config = {"seed": SEED, "n": 2, "m": 2, "s_x": 0, "s_y": 0, "c_x": 1, "c_y": 1}
    config |= {"x0": "0.1,5", "y0": "0.1,5", "t_end": 4, "track": "all"}
    runs: list[Run] = []
    for competition in ("multiplicative", "additive"):
        for dt in P2_3_STEPS:
            flags = {**config, "competition": competition, "dt": dt, "series_every": dt}
            runs.append((f"{competition}_dt{dt}", flags))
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


def p2_5() -> list[Run]:
    """Effect of size on the dynamics of the contact model (p = 0.3):
    - norm_*: normalised model for growing n = m, three matrices each, reference T and dt.
    - unnorm_*: without the denominators, T = 10, dt halved three times. The assignment asks
      for n = m = 50, 100, 200; the larger sizes show where dt = 0.05 stops being stable."""
    contacts = {"seed": SEED, "interaction": "contacts", "p": 0.3}
    runs: list[Run] = []
    for n in (50, 100, 200, 400, 800):
        for matrix_seed in MATRIX_SEEDS:
            flags = {**contacts, "n": n, "m": n, "matrix_seed": matrix_seed, "series_every": 1}
            runs.append((f"norm_n{n}_matrix{matrix_seed}", flags))
    for n in (50, 100, 200, 400, 800, 1600):
        for dt in (0.05, 0.025, 0.0125, 0.00625):
            flags = {**contacts, "n": n, "m": n, "matrix_seed": 1, "normalise": "false"}
            flags |= {"t_end": 10, "dt": dt, "series_every": 0.1}
            runs.append((f"unnorm_n{n}_dt{dt}", flags))
    return runs


def p2_5_cost() -> list[Run]:
    """Effect of size on the cost, kept apart from P2.5 so the timings can be rerun alone on
    a quiet machine. No output, so wall_seconds is the step loop only. Contacts take 200
    steps (T = 10); the global model is far cheaper per step, so it takes 4000 (T = 200) to
    be measurable. A first warm-up run brings the CPU to its sustained clock and is not
    used. Three repetitions of each size, compared through the time per step."""
    contacts = {"seed": SEED, "interaction": "contacts", "p": 0.3}
    warm_up = {**contacts, "n": 800, "m": 800, "t_end": 10, "series_every": 0}
    runs: list[Run] = [("warm_up", warm_up)]
    for repetition in (1, 2, 3):
        for n in (50, 100, 200, 400, 800, 1600, 3200):
            timing = {"seed": SEED, "n": n, "m": n, "series_every": 0}
            runs.append(
                (f"time_contacts_n{n}_rep{repetition}", {**contacts, **timing, "t_end": 10})
            )
            runs.append((f"time_global_n{n}_rep{repetition}", {**timing, "t_end": 200}))
    return runs


# Experiment name -> (executable, runs).
EXPERIMENTS: dict[str, tuple[str, list[Run]]] = {
    "P2.1": ("agents", p2_1()),
    "P2.2": ("agents", p2_2()),
    "P2.3": ("agents", p2_3()),
    "P2.4": ("agents", p2_4()),
    "P2.5": ("agents", p2_5()),
    "P2.5-cost": ("agents", p2_5_cost()),
}


def cpu_name() -> str:
    if sys.platform == "win32":
        import winreg

        key = winreg.OpenKey(
            winreg.HKEY_LOCAL_MACHINE, r"HARDWARE\DESCRIPTION\System\CentralProcessor\0"
        )
        return str(winreg.QueryValueEx(key, "ProcessorNameString")[0]).strip()
    if sys.platform == "darwin":
        command = ["sysctl", "-n", "machdep.cpu.brand_string"]
        return subprocess.run(command, capture_output=True, text=True).stdout.strip()
    for line in Path("/proc/cpuinfo").read_text().splitlines():
        if line.startswith("model name"):
            return line.split(":", 1)[1].strip()
    return platform.processor() or "unknown"


def memory_gb() -> str:
    if sys.platform == "win32":
        import ctypes

        class MemoryStatus(ctypes.Structure):
            _fields_ = [("length", ctypes.c_ulong), ("load", ctypes.c_ulong)] + [
                (name, ctypes.c_ulonglong)
                for name in (
                    "total",
                    "available",
                    "total_page",
                    "available_page",
                    "total_virtual",
                    "available_virtual",
                    "available_extended",
                )
            ]

        status = MemoryStatus()
        status.length = ctypes.sizeof(MemoryStatus)
        ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status))
        return f"{status.total / 2**30:.1f}"
    if sys.platform == "darwin":
        command = ["sysctl", "-n", "hw.memsize"]
        total = int(subprocess.run(command, capture_output=True, text=True).stdout)
        return f"{total / 2**30:.1f}"
    for line in Path("/proc/meminfo").read_text().splitlines():
        if line.startswith("MemTotal"):
            return f"{int(line.split()[1]) / 2**20:.1f}"
    return "unknown"


def write_machine(folder: Path) -> None:
    """The hardware an experiment ran on, which the report must state for timings."""
    folder.mkdir(parents=True, exist_ok=True)
    with open(folder / "machine.csv", "w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["key", "value"])
        writer.writerow(["cpu", cpu_name()])
        writer.writerow(["logical_cores", os.cpu_count()])
        writer.writerow(["memory_gb", memory_gb()])
        writer.writerow(["os", platform.platform()])


def run_experiment(name: str) -> None:
    executable, runs = EXPERIMENTS[name]
    program = BUILD / (executable + (".exe" if sys.platform == "win32" else ""))
    if not program.exists():
        sys.exit(f"{program} not found: build the project first")
    write_machine(DATA / name)
    for run_name, flags in runs:
        out = DATA / name / run_name
        # A run without series writes no series.csv, so an old one would be read instead.
        shutil.rmtree(out, ignore_errors=True)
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
