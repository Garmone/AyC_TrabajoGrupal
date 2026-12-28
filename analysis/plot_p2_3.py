"""P2.3, positivity: multiplicative vs additive competition at the boundary x_1 = 0.

Reads data/P2.3/ (uv run analysis/run_experiments.py P2.3): n = m = 2, no synergy,
c = c' = 1, x(0) = y(0) = (0.1, 5), each competition form with dt from 0.4 to 0.00078125.
Writes two figures:
- p2_3_trajectories.png: x_1(t) for every dt, both forms (symmetric log scale, so the
  sign and the size of the values both show), and |x_1| of the multiplicative form on a
  log scale with its negative values marked.
- p2_3_convergence.png: time at which x_1 crosses zero against dt, and its distance from
  the finest dt (first order if it comes from the model).
The numbers for the report are printed: for every run, when x_1 first went negative, the
crossing time interpolated between the two steps around it, the sign changes, and for the
multiplicative form the smallest Euler factor 1 + dt g (x_1 changes sign when it is < 0).
"""

from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from run_experiments import P2_3_STEPS

ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "data" / "P2.3"
FIGURES = ROOT / "figures"

FORMS = {"multiplicative": "multiplicative: c x₁ x₂", "additive": "additive: c x₂"}
STEPS = P2_3_STEPS
FINEST = STEPS[-1]
LINEAR_BELOW = 1e-3  # symlog: linear inside ±1e-3, logarithmic outside

# Coarse steps dark, fine ones light, the same in every panel.
_SHADES = plt.get_cmap("viridis")(np.linspace(0, 0.85, len(STEPS)))
STEP_COLORS = dict(zip(STEPS, _SHADES, strict=True))


def read_key_values(path: Path) -> pd.Series:
    return pd.read_csv(path, dtype=str).set_index("key")["value"]


def run_name(form: str, dt: float) -> str:
    return f"{form}_dt{dt}"


def x1(form: str, dt: float) -> pd.DataFrame:
    """t and x_1 at every step, x_2 alongside. Aborted runs are kept: running away is a
    result here, and the last row is the state that stopped the run."""
    trajectories = pd.read_csv(RUNS / run_name(form, dt) / "trajectories.csv")
    x = trajectories[trajectories["set"] == "X"]
    wide = x.pivot(index="t", columns="agent", values="production").reset_index()
    return wide.rename(columns={0: "x1", 1: "x2"})


def crossing_time(path: pd.DataFrame) -> float:
    """Where x_1 first reaches zero, interpolated linearly between the last step with
    x_1 >= 0 and the first with x_1 < 0. NaN if it never goes negative."""
    negative = np.flatnonzero(path["x1"].to_numpy() < 0)
    if len(negative) == 0:
        return np.nan
    k = negative[0]
    t0, t1 = path["t"].iloc[k - 1], path["t"].iloc[k]
    a, b = path["x1"].iloc[k - 1], path["x1"].iloc[k]
    return t0 + a * (t1 - t0) / (a - b)


def plot_trajectories(title: str) -> None:
    fig, axes = plt.subplots(1, 3, figsize=(14, 4.5))
    for ax, form in zip(axes[:2], FORMS, strict=True):
        for dt in STEPS:
            path = x1(form, dt)
            ax.plot(path["t"], path["x1"], color=STEP_COLORS[dt], label=f"dt = {dt}")
        ax.set_yscale("symlog", linthresh=LINEAR_BELOW)
        ax.axhline(0, color="black", linewidth=0.8)
        ax.set(xlabel="t", ylabel="x₁ (symmetric log scale)", title=FORMS[form])
    # The upper right of the additive panel is empty: x_1 is negative there for every dt.
    axes[1].legend(frameon=False, fontsize=8, loc="upper right", ncol=2)

    # |x_1| on a log scale shows the sign changes too small for the symmetric log scale.
    size = axes[2]
    for dt in STEPS:
        path = x1("multiplicative", dt)
        size.plot(path["t"], path["x1"].abs(), color=STEP_COLORS[dt], linewidth=1)
        negative = path[path["x1"] < 0]
        size.scatter(negative["t"], negative["x1"].abs(), color=STEP_COLORS[dt], marker="v", s=12)
    size.scatter([], [], color="grey", marker="v", s=12, label="x₁ < 0")
    size.set(
        yscale="log",
        xlabel="t",
        ylabel="|x₁| (log scale)",
        title="multiplicative, size and sign of x₁",
    )
    size.legend(frameon=False, fontsize=8, loc="lower left")
    for ax in axes:
        ax.grid(color="#e5e5e5", linewidth=0.8)
        ax.spines[["top", "right"]].set_visible(False)
    fig.suptitle(title)
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_3_trajectories.png", dpi=150)


def plot_convergence(title: str) -> None:
    fig, (times, errors) = plt.subplots(1, 2, figsize=(11, 4.2))
    for form, marker in (("additive", "o"), ("multiplicative", "x")):
        steps = np.array(STEPS)
        crossings = np.array([crossing_time(x1(form, dt)) for dt in STEPS])
        shown = ~np.isnan(crossings)
        times.plot(steps[shown], crossings[shown], marker=marker, linestyle="-", label=FORMS[form])
    times.set(
        xscale="log",
        yscale="log",
        xlabel="dt",
        ylabel="first crossing of x₁ = 0",
        title="Crossing time (no point: x₁ never negative)",
    )
    times.legend(frameon=False, fontsize=8)

    steps = np.array(STEPS[:-1])
    reference = crossing_time(x1("additive", FINEST))
    distance = [abs(crossing_time(x1("additive", dt)) - reference) for dt in steps]
    errors.loglog(steps, distance, marker="o", label="additive")
    errors.loglog(steps, distance[-1] * steps / steps[-1], ":", color="grey", label="slope 1")
    errors.set(
        xlabel="dt",
        ylabel=f"|crossing(dt) − crossing(dt = {FINEST})|",
        title="Additive crossing against the finest step",
    )
    errors.legend(frameon=False, fontsize=8)
    for ax in (times, errors):
        ax.grid(color="#e5e5e5", linewidth=0.8, which="both")
        ax.spines[["top", "right"]].set_visible(False)
    fig.suptitle(title)
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_3_convergence.png", dpi=150)


def euler_factor(form: str, dt: float, r1: float, k: float, c: float) -> float:
    """Smallest 1 + dt g over the run, with g = r_1 (1 - x_1/K) - c x_2 (n = 2). Without
    synergy the multiplicative step is x_1 <- x_1 (1 + dt g), so x_1 changes sign exactly
    when this factor is negative, whatever the model does."""
    path = x1(form, dt)
    g = r1 * (1 - path["x1"] / k) - c * path["x2"]
    return float((1 + dt * g).min())


def print_numbers() -> None:
    params = read_key_values(RUNS / run_name("additive", FINEST) / "params.csv")
    k, c = float(params["k_x"]), float(params["c_x"])
    initial = pd.read_csv(RUNS / run_name("additive", FINEST) / "initial.csv")
    x = initial[initial["set"] == "X"]["production"].to_numpy()
    r1 = initial[initial["set"] == "X"]["r"].iloc[0]
    print(f"x(0) = {x.tolist()}, r_1 = {r1:.6f}, K = {k:g}, c = {c:g}, no synergy")
    print(
        f"dx_1/dt at t = 0: multiplicative {x[0] * (r1 * (1 - x[0] / k) - c * x[1]):+.4f}, "
        f"additive {r1 * x[0] * (1 - x[0] / k) - c * x[1]:+.4f}; "
        f"with x_1 = 0: multiplicative 0, additive {-c * x[1]:+.4f}"
    )
    print(
        "form            dt         status            first t<0   crossing    "
        "sign changes  min x_1        min 1+dt*g"
    )
    for form in FORMS:
        for dt in STEPS:
            summary = read_key_values(RUNS / run_name(form, dt) / "summary.csv")
            path = x1(form, dt)
            signs = np.sign(path["x1"].to_numpy())
            changes = int(np.count_nonzero(np.diff(signs[signs != 0])))
            status = "ok" if summary["status"] == "ok" else f"abort t={float(summary['t_final']):g}"
            factor = euler_factor(form, dt, r1, k, c) if form == "multiplicative" else np.nan
            print(
                f"{form:15} {dt:<10g} {status:17} {float(summary['first_negative_t']):<11.5g} "
                f"{crossing_time(path):<11.5g} {changes:<13d} {path['x1'].min():<14.4g} "
                f"{factor:.4g}"
            )


def main() -> None:
    FIGURES.mkdir(exist_ok=True)
    title = "P2.3: positivity, n = m = 2, s = s' = 0, c = c' = 1, x(0) = (0.1, 5), seed 2026"
    plot_trajectories(title)
    plot_convergence(title)
    print_numbers()
    print(f"wrote figures to {FIGURES}")


if __name__ == "__main__":
    main()
