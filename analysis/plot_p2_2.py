"""P2.2, synergy and competition: the global model with and without each interaction.

Reads data/P2.2/ (uv run analysis/run_experiments.py P2.2) and writes three figures:
- p2_2_mean_sd.png: mean and standard deviation of each set over time, for the three cases,
  with the mean-field predictions of H2 (table 4 of the initial approach) as dotted lines.
- p2_2_trajectories.png: the slowest, median and fastest agent (by growth rate r) of each set.
- p2_2_final_vs_r.png: production at T against the growth rate r, every agent.
The numbers for the report are printed: final mean, sd and range per case next to the
predictions, when each case settles, and how far no synergy still was from steady state at
T = 200 (compared with the same run to T = 1000).
"""

from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "data" / "P2.2"
FIGURES = ROOT / "figures"

CASES = {
    "reference": "reference",
    "no_synergy": "no synergy (s = s' = 0)",
    "no_competition": "no competition (c = c' = 0)",
}
LONG_RUN = "no_synergy_T1000"
COLORS = {"reference": "#257de0", "no_synergy": "#f47230", "no_competition": "#00b894"}
MARKERS = {"X": "o", "Y": "^"}

# Table 4 of the initial approach (H2), written before any run: mean, sd, range.
PREDICTED = {
    "reference": (5.7, 0.5, (4.7, 6.5)),
    "no_synergy": (4.2, 1.2, (1.6, 5.8)),
    "no_competition": (13.4, 0.55, (12.7, 14.6)),
}


def read_key_values(path: Path) -> pd.Series:
    return pd.read_csv(path, dtype=str).set_index("key")["value"]


def read_csv(run: str, file: str) -> pd.DataFrame:
    summary = read_key_values(RUNS / run / "summary.csv")
    if summary["status"] != "ok":
        raise SystemExit(f"{run} stopped early: {summary['reason']} at t={summary['t_final']}")
    return pd.read_csv(RUNS / run / file)


def style(ax: plt.Axes) -> None:
    ax.grid(color="#e5e5e5", linewidth=0.8)
    ax.spines[["top", "right"]].set_visible(False)


def plot_mean_sd(title: str) -> None:
    fig, axes = plt.subplots(2, 2, figsize=(11, 6.5), sharex=True)
    for case, label in CASES.items():
        series = read_csv(case, "series.csv")
        mean, sd, _ = PREDICTED[case]
        for column, name in enumerate(["X", "Y"]):
            group = series[series["set"] == name]
            color = COLORS[case]
            axes[0, column].plot(group["t"], group["mean"], color=color, label=label)
            axes[1, column].plot(group["t"], group["sd"], color=color, label=label)
            axes[0, column].axhline(mean, color=color, linestyle=":", linewidth=1)
            axes[1, column].axhline(sd, color=color, linestyle=":", linewidth=1)
    for column, name in enumerate(["X", "Y"]):
        axes[0, column].set(title=f"Set {name}", ylabel="mean production")
        axes[1, column].set(xlabel="t", ylabel="standard deviation")
    axes[0, 0].plot([], [], color="grey", linestyle=":", linewidth=1, label="H2 prediction")
    axes[0, 0].legend(frameon=False, loc="center right", bbox_to_anchor=(1, 0.62), fontsize=8)
    for ax in axes.flat:
        style(ax)
    fig.suptitle(title)
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_2_mean_sd.png", dpi=150)


def representative_agents(initial: pd.DataFrame, name: str) -> list[tuple[str, int, float]]:
    """The agents of one set with the smallest, median and largest growth rate."""
    ranked = initial[initial["set"] == name].sort_values("r").reset_index(drop=True)
    picks = {"slowest": 0, "median": len(ranked) // 2, "fastest": len(ranked) - 1}
    return [(kind, int(ranked.loc[i, "agent"]), ranked.loc[i, "r"]) for kind, i in picks.items()]


def plot_trajectories(title: str) -> None:
    fig, axes = plt.subplots(2, 3, figsize=(13, 6.5), sharex=True, sharey=True)
    linestyles = {"slowest": ":", "median": "--", "fastest": "-"}
    # Same seed in every case, so the same agents are picked in all three panels.
    initial = read_csv("reference", "initial.csv")
    for column, (case, label) in enumerate(CASES.items()):
        trajectories = read_csv(case, "trajectories.csv")
        for row, name in enumerate(["X", "Y"]):
            ax = axes[row, column]
            for kind, agent, r in representative_agents(initial, name):
                mine = trajectories[
                    (trajectories["set"] == name) & (trajectories["agent"] == agent)
                ]
                ax.plot(
                    mine["t"],
                    mine["production"],
                    color=COLORS[case],
                    linestyle=linestyles[kind],
                    label=f"{kind}, r = {r:.3f}",
                )
            ax.set(title=f"{label}, set {name}" if row == 0 else f"set {name}")
            ax.legend(frameon=False, fontsize=8)
            style(ax)
    for ax in axes[1]:
        ax.set(xlabel="t")
    for ax in axes[:, 0]:
        ax.set(ylabel="production")
    fig.suptitle(title)
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_2_trajectories.png", dpi=150)


def plot_final_vs_r(title: str) -> None:
    fig, ax = plt.subplots(figsize=(7, 4.5))
    for case, label in CASES.items():
        final = read_csv(case, "final.csv")
        for name, marker in MARKERS.items():
            mine = final[final["set"] == name]
            ax.scatter(
                mine["r"],
                mine["production"],
                color=COLORS[case],
                marker=marker,
                s=14,
                linewidths=0,
            )
        ax.scatter([], [], color=COLORS[case], marker="s", s=14, label=label)
    for name, marker in MARKERS.items():
        ax.scatter([], [], color="grey", marker=marker, s=14, label=f"set {name}")
    ax.set(xlabel="growth rate r", ylabel="production at T")
    # The band between the no-competition agents and the others is empty.
    ax.legend(frameon=False, fontsize=8, loc="center", bbox_to_anchor=(0.5, 0.62), ncol=2)
    style(ax)
    fig.suptitle(title)
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_2_final_vs_r.png", dpi=150)


def settling_time(series: pd.DataFrame, tolerance: float = 0.01) -> float:
    """First sampled t after which the mean of both sets stays within tolerance (relative)
    of its value at T."""
    times = np.sort(series["t"].unique())
    inside = np.ones(len(times), dtype=bool)
    for name in ("X", "Y"):
        mean = series[series["set"] == name].sort_values("t")["mean"].to_numpy()
        inside &= np.abs(mean - mean[-1]) <= tolerance * abs(mean[-1])
    outside = np.flatnonzero(~inside)
    return times[0] if len(outside) == 0 else times[outside[-1] + 1]


def print_numbers() -> None:
    print("Production at T per case (population sd), next to the H2 prediction:")
    for case in CASES:
        final = read_csv(case, "final.csv")
        mean, sd, (low, high) = PREDICTED[case]
        print(f"  {case}: predicted mean {mean}, sd {sd}, range {low}-{high}")
        for name in ("X", "Y"):
            z = final[final["set"] == name]["production"]
            print(
                f"    {name}: mean {z.mean():.4f} sd {z.std(ddof=0):.4f} "
                f"range {z.min():.4f}-{z.max():.4f}"
            )
    print("Time after which both means stay within 1 % of their value at T:")
    for case in CASES:
        print(f"  {case:15} t = {settling_time(read_csv(case, 'series.csv')):g}")

    at_200 = read_csv("no_synergy", "final.csv")["production"].to_numpy()
    long = read_csv(LONG_RUN, "trajectories.csv")
    at_1000 = read_csv(LONG_RUN, "final.csv")["production"].to_numpy()
    worst = np.argmax(np.abs(at_1000 - at_200))
    print(
        f"No synergy, T = 200 vs T = 1000: largest change of one agent "
        f"{at_200[worst]:.4f} -> {at_1000[worst]:.4f}, "
        f"mean change {np.mean(at_1000 - at_200):+.2e}"
    )
    # Largest change of any agent over the last 100 time units of the long run.
    last = long[long["t"] >= long["t"].max() - 100]
    drift = last.groupby(["set", "agent"])["production"].agg(lambda z: z.max() - z.min()).max()
    print(f"No synergy, largest change of one agent over t in [900, 1000]: {drift:.2e}")


def main() -> None:
    FIGURES.mkdir(exist_ok=True)
    params = read_key_values(RUNS / "reference" / "params.csv")
    title = f"P2.2: synergy and competition, global model, seed {params['seed']}"
    title += f", T = {params['t_end']}, dt = {params['dt']}"
    plot_mean_sd(title)
    plot_trajectories(title)
    plot_final_vs_r(title)
    print_numbers()
    print(f"wrote figures to {FIGURES}")


if __name__ == "__main__":
    main()
