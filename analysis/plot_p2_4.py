"""P2.4, contact structure: the global model vs contact matrices with p = 0.3 and p = 1.

Reads data/P2.4/ (uv run analysis/run_experiments.py P2.4) and writes two figures:
- p2_4_mean_sd.png: mean and standard deviation of each set over time, for every run.
- p2_4_heterogeneity.png: final production against the growth rate r, and against each
  agent's number of synergy and competition contacts (degrees.csv).
The numbers for the report are printed: final mean and sd per run, the p = 1 vs global
difference, and how much of the final spread r and the contact counts explain.
"""

from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "data" / "P2.4"
FIGURES = ROOT / "figures"

GLOBAL = "global"
P_ONE = "p1"
MATRIX_RUNS = ["p0.3_matrix1", "p0.3_matrix2", "p0.3_matrix3"]

# One color per condition; the three p = 0.3 matrices share one.
COLORS = {"global": "#257de0", "p = 0.3": "#f47230", "p = 1": "#00b894"}
MARKERS = {"X": "o", "Y": "^"}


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
    runs = [(GLOBAL, "global", "-", 3.0)] + [(r, "p = 0.3", "-", 1.5) for r in MATRIX_RUNS]
    # Thin and dashed on top of a thick global line: the two coincide.
    runs.append((P_ONE, "p = 1", "--", 1.5))
    for run, condition, linestyle, width in runs:
        series = read_csv(run, "series.csv")
        # Label each condition once, so the three matrices share one legend entry.
        label = {GLOBAL: "global", MATRIX_RUNS[0]: "p = 0.3 (3 matrices)", P_ONE: "p = 1"}.get(run)
        for column, name in enumerate(["X", "Y"]):
            group = series[series["set"] == name]
            line = {"color": COLORS[condition], "linestyle": linestyle, "linewidth": width}
            axes[0, column].plot(group["t"], group["mean"], **line, label=label)
            axes[1, column].plot(group["t"], group["sd"], **line, label=label)
    for column, name in enumerate(["X", "Y"]):
        axes[0, column].set(title=f"Set {name}", ylabel="mean production")
        axes[1, column].set(xlabel="t", ylabel="standard deviation")
    axes[0, 0].legend(frameon=False, loc="lower right")
    for ax in axes.flat:
        style(ax)
    fig.suptitle(title)
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_4_mean_sd.png", dpi=150)


def final_with_degrees(run: str) -> pd.DataFrame:
    """Final production, growth rate and contact counts of every agent of one run."""
    final = read_csv(run, "final.csv")
    degrees = read_csv(run, "degrees.csv")
    return final.merge(degrees, on=["set", "agent"]).assign(run=run)


def r_squared(df: pd.DataFrame, columns: list[str]) -> float:
    """Fraction of the variance of the final production explained by a linear fit."""
    design = np.column_stack([np.ones(len(df))] + [df[c].to_numpy(float) for c in columns])
    y = df["production"].to_numpy(float)
    coefficients, *_ = np.linalg.lstsq(design, y, rcond=None)
    residuals = y - design @ coefficients
    return 1 - residuals.var() / y.var()


def plot_heterogeneity(title: str) -> None:
    global_final = read_csv(GLOBAL, "final.csv")
    contacts = pd.concat([final_with_degrees(run) for run in MATRIX_RUNS])

    fig, (by_r, by_synergy, by_competition) = plt.subplots(1, 3, figsize=(13, 4), sharey=True)
    for name, marker in MARKERS.items():
        mine = contacts[contacts["set"] == name]
        points = {"marker": marker, "s": 14, "alpha": 0.5, "linewidths": 0}
        by_r.scatter(
            mine["r"],
            mine["production"],
            color=COLORS["p = 0.3"],
            **points,
            label=f"p = 0.3, set {name}",
        )
        by_synergy.scatter(
            mine["other_set"],
            mine["production"],
            color=COLORS["p = 0.3"],
            **points,
            label=f"set {name}",
        )
        by_competition.scatter(
            mine["same_set"],
            mine["production"],
            color=COLORS["p = 0.3"],
            **points,
            label=f"set {name}",
        )
    # Global on top, after every set of the contact runs, so the legend lists conditions.
    for name, marker in MARKERS.items():
        theirs = global_final[global_final["set"] == name]
        by_r.scatter(
            theirs["r"],
            theirs["production"],
            color=COLORS["global"],
            marker=marker,
            s=14,
            linewidths=0,
            label=f"global, set {name}",
        )

    by_r.set(xlabel="growth rate r", ylabel="production at T", title="Growth rate")
    by_synergy.set(
        xlabel="contacts with the other set (row or column of D)",
        title="Synergy contacts (p = 0.3)",
    )
    by_competition.set(
        xlabel="contacts within the own set (row of A or B)", title="Competition contacts (p = 0.3)"
    )
    by_r.legend(frameon=False, fontsize=8)
    by_synergy.legend(frameon=False, fontsize=8)
    for ax in (by_r, by_synergy, by_competition):
        style(ax)
    fig.suptitle(title + " (three matrices pooled)")
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_4_heterogeneity.png", dpi=150)

    print("Share of the variance of the final production explained by a linear fit (R²):")
    print(f"  global, r only:                      {r_squared(global_final, ['r']):.3f}")
    print(f"  p = 0.3, r only:                     {r_squared(contacts, ['r']):.3f}")
    print(
        f"  p = 0.3, contacts only:              "
        f"{r_squared(contacts, ['other_set', 'same_set']):.3f}"
    )
    print(
        f"  p = 0.3, r and contacts:             "
        f"{r_squared(contacts, ['r', 'other_set', 'same_set']):.3f}"
    )
    for column in ("r", "other_set", "same_set"):
        print(
            f"  correlation of production with {column:9}: "
            f"{contacts['production'].corr(contacts[column]):+.3f}"
        )


def print_final_stats() -> None:
    print("Final mean and sd (population) per run:")
    for run in [GLOBAL, *MATRIX_RUNS, P_ONE]:
        series = read_csv(run, "series.csv")
        last = series[series["t"] == series["t"].max()].set_index("set")
        cells = ", ".join(
            f"{name}: mean {last.loc[name, 'mean']:.4f} sd {last.loc[name, 'sd']:.4f}"
            for name in ("X", "Y")
        )
        print(f"  {run:13} {cells}")

    # Every agent at every sampled time, not only the final state.
    a = read_csv(P_ONE, "trajectories.csv")["production"].to_numpy()
    b = read_csv(GLOBAL, "trajectories.csv")["production"].to_numpy()
    print(
        f"p = 1 vs global, max relative difference over all agents and times: "
        f"{np.max(np.abs(a - b) / np.abs(b)):.2e}"
    )


def main() -> None:
    FIGURES.mkdir(exist_ok=True)
    params = read_key_values(RUNS / MATRIX_RUNS[0] / "params.csv")
    title = f"P2.4: global vs contact matrices, seed {params['seed']}, T = {params['t_end']}"
    plot_mean_sd(title)
    plot_heterogeneity(title)
    print_final_stats()
    print(f"wrote figures to {FIGURES}")


if __name__ == "__main__":
    main()
