"""P2.5, system size and computational cost of the contact model (p = 0.3).

Reads data/P2.5/ and data/P2.5-cost/ (uv run analysis/run_experiments.py P2.5 P2.5-cost)
and writes three figures:
- p2_5_normalised.png: with the denominators (T = 200). Mean and sd of set X over time
  for each n (matrix 1), and the final sd against n for every matrix.
- p2_5_unnormalised.png: without the denominators (T = 10). Mean and sd of set X over time
  with the finest dt, and how much the final state changes with dt.
- p2_5_cost.png: measured time per step against n for the dense contact model and the
  global model with totals, next to the O(n^2) and O(n) estimates.
The numbers for the report are printed, with the machine and compiler they come from.
"""

from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "data" / "P2.5"
COST_RUNS = ROOT / "data" / "P2.5-cost"
FIGURES = ROOT / "figures"

NORM_SIZES = [50, 100, 200, 400, 800]
MATRIX_SEEDS = [1, 2, 3]
UNNORM_SIZES = [50, 100, 200, 400, 800, 1600]
DTS = [0.05, 0.025, 0.0125, 0.00625]
TIME_SIZES = [50, 100, 200, 400, 800, 1600, 3200]
REPETITIONS = [1, 2, 3]
FIT_FROM = 200  # smaller sizes are dominated by fixed costs, not by the O(n^2) work

MARKERS = {"X": "o", "Y": "^"}
CONTACTS_COLOR, GLOBAL_COLOR = "#f47230", "#257de0"  # same roles as in the P2.4 figures


def read_key_values(path: Path) -> pd.Series:
    return pd.read_csv(path, dtype=str).set_index("key")["value"]


def summary(run: str, folder: Path = RUNS) -> pd.Series:
    return read_key_values(folder / run / "summary.csv")


def read(run: str, file: str) -> pd.DataFrame:
    return pd.read_csv(RUNS / run / file)


def size_colors(sizes: list[int]) -> dict[int, tuple]:
    """Sequential blues, light for small n and dark for large n."""
    shades = plt.get_cmap("Blues")(np.linspace(0.35, 0.95, len(sizes)))
    return dict(zip(sizes, shades, strict=True))


def style(ax: plt.Axes) -> None:
    ax.grid(color="#e5e5e5", linewidth=0.8)
    ax.spines[["top", "right"]].set_visible(False)


def log_size_axis(ax: plt.Axes, sizes: list[int]) -> None:
    ax.set_xscale("log")
    ax.set_xticks(sizes, [str(n) for n in sizes])
    ax.minorticks_off()


def plot_over_time(mean_ax: plt.Axes, sd_ax: plt.Axes, runs: dict[int, str]) -> None:
    colors = size_colors(list(runs))
    for n, run in runs.items():
        series = read(run, "series.csv")
        x = series[series["set"] == "X"]
        mean_ax.plot(x["t"], x["mean"], color=colors[n], linewidth=1.5, label=f"n = m = {n}")
        sd_ax.plot(x["t"], x["sd"], color=colors[n], linewidth=1.5, label=f"n = m = {n}")
    mean_ax.set(xlabel="t", ylabel="mean production of X")
    sd_ax.set(xlabel="t", ylabel="standard deviation of X")
    mean_ax.legend(frameon=False)


def final_stats(run: str) -> pd.DataFrame:
    """Mean and population sd of each set at the last sampled time."""
    series = read(run, "series.csv")
    return series[series["t"] == series["t"].max()].set_index("set")[["mean", "sd"]]


def plot_normalised() -> None:
    fig, (mean_ax, sd_ax, final_ax) = plt.subplots(1, 3, figsize=(14, 4))
    plot_over_time(mean_ax, sd_ax, {n: f"norm_n{n}_matrix1" for n in NORM_SIZES})
    mean_ax.set_title("Mean over time (matrix 1)")
    sd_ax.set_title("Dispersion over time (matrix 1)")

    rows = []
    for n in NORM_SIZES:
        for seed in MATRIX_SEEDS:
            stats = final_stats(f"norm_n{n}_matrix{seed}")
            for name in ("X", "Y"):
                rows.append({"n": n, "matrix": seed, "set": name, **stats.loc[name]})
    final = pd.DataFrame(rows)
    for name, marker in MARKERS.items():
        mine = final[final["set"] == name]
        final_ax.scatter(
            mine["n"],
            mine["sd"],
            marker=marker,
            s=24,
            color="#1f5fa8",
            alpha=0.7,
            linewidths=0,
            label=f"set {name}",
        )
    log_size_axis(final_ax, NORM_SIZES)
    final_ax.set(
        xlabel="n = m",
        ylabel="standard deviation at T",
        title="Final dispersion, three matrices per n",
    )
    final_ax.legend(frameon=False)
    for ax in (mean_ax, sd_ax, final_ax):
        style(ax)
    fig.suptitle("P2.5: contact model with normalisation, p = 0.3, seed 2026, T = 200")
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_5_normalised.png", dpi=150)

    print("With normalisation, at T = 200 (mean over the three matrices, range in brackets):")
    table = final.groupby(["n", "set"]).agg(
        mean=("mean", "mean"), sd=("sd", "mean"), sd_min=("sd", "min"), sd_max=("sd", "max")
    )
    for (n, name), row in table.iterrows():
        print(
            f"  n = {n:4}, {name}: mean {row['mean']:.3f}, "
            f"sd {row['sd']:.3f} [{row['sd_min']:.3f}, {row['sd_max']:.3f}]"
        )


def plot_unnormalised() -> None:
    finest = DTS[-1]
    fig, (mean_ax, sd_ax, dt_ax) = plt.subplots(1, 3, figsize=(14, 4))
    plot_over_time(mean_ax, sd_ax, {n: f"unnorm_n{n}_dt{finest}" for n in UNNORM_SIZES})
    mean_ax.set_title(f"Mean over time (Δt = {finest})")
    sd_ax.set_title(f"Dispersion over time (Δt = {finest})")

    colors = size_colors(UNNORM_SIZES)
    aborted = []
    print("Without normalisation, at T = 10:")
    for n in UNNORM_SIZES:
        reference = read(f"unnorm_n{n}_dt{finest}", "final.csv")["production"].to_numpy()
        dts, differences = [], []
        for dt in DTS:
            run = f"unnorm_n{n}_dt{dt}"
            status = summary(run)
            if status["status"] != "ok":
                aborted.append(
                    f"n = {n}, Δt = {dt}: aborted ({status['reason']}) "
                    f"at t = {float(status['t_final']):.3g}"
                )
                print(f"  n = {n:4}, dt = {dt:<7}: {aborted[-1].split(': ', 1)[1]}")
                continue
            final = read(run, "final.csv")
            difference = np.max(np.abs(final["production"].to_numpy() - reference))
            mean_x = final.loc[final["set"] == "X", "production"].mean()
            print(
                f"  n = {n:4}, dt = {dt:<7}: mean X {mean_x:.4f}, "
                f"max change vs dt = {finest}: {difference:.2e}"
            )
            if dt != finest:
                dts.append(dt)
                differences.append(difference)
        dt_ax.plot(
            dts,
            differences,
            marker="o",
            markersize=5,
            color=colors[n],
            linewidth=1.5,
            label=f"n = m = {n}",
        )
    dt_ax.set(
        xscale="log",
        yscale="log",
        xlabel="Δt",
        ylabel=f"max over agents |x(T; Δt) − x(T; {finest})|",
        title="Dependence on Δt (missing points: aborted)",
    )
    dt_ax.set_xticks(DTS[:-1], [str(dt) for dt in DTS[:-1]])
    dt_ax.minorticks_off()
    for ax in (mean_ax, sd_ax, dt_ax):
        style(ax)
    fig.suptitle("P2.5: contact model without normalisation, p = 0.3, seed 2026, T = 10")
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_5_unnormalised.png", dpi=150)
    for line in aborted:
        print(f"  aborted: {line}")


def time_per_step(model: str) -> pd.DataFrame:
    """Median, minimum and maximum over the repetitions of wall_seconds / steps."""
    rows = []
    for n in TIME_SIZES:
        times = []
        for repetition in REPETITIONS:
            s = summary(f"time_{model}_n{n}_rep{repetition}", COST_RUNS)
            times.append(float(s["wall_seconds"]) / int(s["steps"]))
        rows.append({"n": n, "median": np.median(times), "min": min(times), "max": max(times)})
    return pd.DataFrame(rows).set_index("n")


def fitted_exponent(times: pd.DataFrame) -> float:
    large = times[times.index >= FIT_FROM]
    return np.polyfit(np.log(large.index), np.log(large["median"]), 1)[0]


def plot_cost(machine: pd.Series, compiler: str) -> None:
    contacts, global_ = time_per_step("contacts"), time_per_step("global")
    sizes = np.array(TIME_SIZES, dtype=float)
    # Dense contact model, n = m: D y and D^T x take 2 n^2 multiply-adds, A x and B y n^2 each.
    multiply_adds = 4 * sizes**2

    fig, (time_ax, rate_ax) = plt.subplots(1, 2, figsize=(12, 4.2))
    for times, color, label in (
        (contacts, CONTACTS_COLOR, "contacts, dense matrices"),
        (global_, GLOBAL_COLOR, "global, precomputed totals"),
    ):
        errors = [times["median"] - times["min"], times["max"] - times["median"]]
        time_ax.errorbar(
            times.index,
            times["median"],
            yerr=errors,
            color=color,
            marker="o",
            markersize=5,
            linewidth=1.5,
            capsize=3,
            label=label,
        )
    # Estimates anchored at the largest size: c n^2 and c n.
    largest = TIME_SIZES[-1]
    time_ax.plot(
        sizes,
        contacts.loc[largest, "median"] * (sizes / largest) ** 2,
        color="#999999",
        linestyle="--",
        linewidth=1,
        label="∝ n² (estimate)",
    )
    time_ax.plot(
        sizes,
        global_.loc[largest, "median"] * (sizes / largest),
        color="#999999",
        linestyle=":",
        linewidth=1,
        label="∝ n (estimate)",
    )
    time_ax.set(yscale="log", ylabel="seconds per step", title="Measured time per step")
    log_size_axis(time_ax, TIME_SIZES)
    time_ax.set_xlabel("n = m")
    time_ax.legend(frameon=False, fontsize=8)

    rate = multiply_adds / contacts["median"].to_numpy() / 1e9
    rate_ax.plot(TIME_SIZES, rate, color=CONTACTS_COLOR, marker="o", markersize=5, linewidth=1.5)
    rate_ax.set(
        ylabel="10⁹ multiply-adds per second",
        ylim=(0, rate.max() * 1.2),
        title="Contacts: estimated operations / measured time",
    )
    log_size_axis(rate_ax, TIME_SIZES)
    rate_ax.set_xlabel("n = m")
    for ax in (time_ax, rate_ax):
        style(ax)
    fig.suptitle(f"P2.5: cost per step, {machine['cpu']}, {compiler}", fontsize=10)
    fig.tight_layout()
    fig.savefig(FIGURES / "p2_5_cost.png", dpi=150)

    print("Time per step (median of 3 repetitions):")
    for n, rate_n in zip(TIME_SIZES, rate, strict=True):
        c, g = contacts.loc[n, "median"], global_.loc[n, "median"]
        print(
            f"  n = {n:4}: contacts {c * 1e3:9.4f} ms, global {g * 1e6:8.3f} µs, "
            f"ratio {c / g:8.0f}, {rate_n:.2f}e9 multiply-adds/s"
        )
    print(
        f"Fitted exponent for n >= {FIT_FROM}: contacts {fitted_exponent(contacts):.2f} "
        f"(estimate 2), global {fitted_exponent(global_):.2f} (estimate 1)"
    )


def main() -> None:
    FIGURES.mkdir(exist_ok=True)
    machine = read_key_values(COST_RUNS / "machine.csv")
    compiler = summary("time_contacts_n50_rep1", COST_RUNS)["compiler"]
    print(
        f"Machine: {machine['cpu']}, {machine['logical_cores']} logical cores, "
        f"{machine['memory_gb']} GB, {machine['os']}"
    )
    print(f"Compiler: {compiler}")
    plot_normalised()
    plot_unnormalised()
    plot_cost(machine, compiler)
    print(f"wrote figures to {FIGURES}")


if __name__ == "__main__":
    main()
