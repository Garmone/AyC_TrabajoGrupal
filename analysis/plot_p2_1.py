"""P2.1, validation: Euler vs the exact logistic solution, and the effect of dt with interactions.

Reads data/P2.1/ (uv run analysis/run_experiments.py P2.1) and writes two figures:
- p2_1_logistic_error.png: max over agents of |x_k - z(t_k)| for dt = 0.05 and 0.025.
- p2_1_reference_dt.png: mean +- sd per set, and the largest per-agent difference between
  the two dt runs of the reference model.
The numbers for the report are printed.
"""

from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "data" / "P2.1"
FIGURES = ROOT / "figures"

DTS = (0.05, 0.025)
SET_COLORS = {"X": "#257de0", "Y": "#f47230"}
DT_COLORS = {0.05: "#257de0", 0.025: "#f47230"}
DT_STYLES = {0.05: "-", 0.025: "--"}


def read_key_values(path: Path) -> pd.Series:
    return pd.read_csv(path, dtype=str).set_index("key")["value"]


def read_run(name: str) -> tuple[pd.Series, pd.DataFrame]:
    """Parameters and trajectories of one run, with t rounded so different dt line up."""
    run = RUNS / name
    summary = read_key_values(run / "summary.csv")
    if summary["status"] != "ok":
        raise SystemExit(f"{name} stopped early: {summary['reason']} at t={summary['t_final']}")
    trajectories = pd.read_csv(run / "trajectories.csv")
    trajectories["t"] = trajectories["t"].round(9)
    return read_key_values(run / "params.csv"), trajectories


def logistic_error(dt: float) -> pd.Series:
    """Largest |x - z(t)| over all agents of both sets, at each sampled t."""
    name = f"logistic_dt{dt}"
    params, trajectories = read_run(name)
    initial = pd.read_csv(RUNS / name / "initial.csv").rename(columns={"production": "z0"})
    df = trajectories.merge(initial, on=["set", "agent"])
    k = df["set"].map({"X": float(params["k_x"]), "Y": float(params["k_y"])})
    exact = k / (1 + (k / df["z0"] - 1) * np.exp(-df["r"] * df["t"]))
    df["error"] = (df["production"] - exact).abs()
    return df.groupby("t")["error"].max()


def style(ax: plt.Axes) -> None:
    ax.grid(color="#e5e5e5", linewidth=0.8)
    ax.spines[["top", "right"]].set_visible(False)


def plot_logistic_error(seed: str, t_end: str) -> None:
    errors = {dt: logistic_error(dt) for dt in DTS}
    fig, ax = plt.subplots(figsize=(6.5, 3.8))
    for dt, error in errors.items():
        error = error[error.index > 0]  # both start from the exact value: log(0) at t = 0
        ax.plot(
            error.index, error, color=DT_COLORS[dt], linestyle=DT_STYLES[dt], label=f"Δt = {dt}"
        )
    ax.set_yscale("log")
    ax.set(
        xlabel="t",
        ylabel=r"$\max_i\ |x_i(t) - z_i(t)|$",
        title=f"P2.1: Euler vs exact logistic (s = c = 0), seed {seed}, T = {t_end}",
    )
    ax.legend(frameon=False)
    style(ax)
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_1_logistic_error.png", dpi=150)

    coarse, fine = (errors[dt].max() for dt in DTS)
    print("Logistic (s = c = 0), max error over agents and t:")
    for dt in DTS:
        print(f"  dt = {dt}: {errors[dt].max():.3e} at t = {errors[dt].idxmax():g}")
    print(f"  ratio = {coarse / fine:.3f} (first-order method: about 2)")


def plot_reference_dt(seed: str, t_end: str) -> None:
    trajectories = {dt: read_run(f"reference_dt{dt}")[1] for dt in DTS}
    both = trajectories[0.05].merge(
        trajectories[0.025], on=["t", "set", "agent"], suffixes=("_coarse", "_fine")
    )
    both["diff"] = (both["production_coarse"] - both["production_fine"]).abs()
    max_diff = both.groupby(["t", "set"])["diff"].max().unstack("set")

    fig, (mean_ax, sd_ax, diff_ax) = plt.subplots(1, 3, figsize=(13, 3.8))
    for dt in DTS:
        series = pd.read_csv(RUNS / f"reference_dt{dt}" / "series.csv")
        for name, group in series.groupby("set"):
            line = {"color": SET_COLORS[name], "linestyle": DT_STYLES[dt]}
            mean_ax.plot(group["t"], group["mean"], **line, label=f"{name}, Δt = {dt}")
            sd_ax.plot(group["t"], group["sd"], **line, label=f"{name}, Δt = {dt}")
    mean_ax.set(xlabel="t", ylabel="mean production", title="Mean per set")
    sd_ax.set(xlabel="t", ylabel="standard deviation", title="Dispersion per set")
    mean_ax.legend(frameon=False)

    max_diff = max_diff[max_diff.index > 0]  # same initial state: the difference is 0 at t = 0
    for name in max_diff.columns:
        diff_ax.plot(max_diff.index, max_diff[name], color=SET_COLORS[name], label=f"set {name}")
    diff_ax.set_yscale("log")
    diff_ax.set(
        xlabel="t",
        ylabel=r"$\max_i\ |x_i^{\Delta t = 0.05} - x_i^{\Delta t = 0.025}|$",
        title="Difference between the two Δt",
    )
    diff_ax.legend(frameon=False)
    for ax in (mean_ax, sd_ax, diff_ax):
        style(ax)

    fig.suptitle(f"P2.1: reference model, seed {seed}, T = {t_end}")
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_1_reference_dt.png", dpi=150)

    final_t = max_diff.index.max()
    print("Reference model, Δt = 0.05 vs 0.025:")
    for name in max_diff.columns:
        print(
            f"  set {name}: max per-agent difference {max_diff[name].max():.3e}, "
            f"at t = {final_t:g}: {max_diff.loc[final_t, name]:.3e}"
        )


def main() -> None:
    FIGURES.mkdir(exist_ok=True)
    params = read_key_values(RUNS / "reference_dt0.05" / "params.csv")
    plot_logistic_error(params["seed"], params["t_end"])
    plot_reference_dt(params["seed"], params["t_end"])
    print(f"wrote figures to {FIGURES}")


if __name__ == "__main__":
    main()
