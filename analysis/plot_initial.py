"""Plot the initial conditions written by the diffusion and agents executables."""

from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data"
FIGURES = ROOT / "figures"


def main() -> None:
    FIGURES.mkdir(exist_ok=True)

    u0 = pd.read_csv(DATA / "diffusion" / "initial.csv")
    fig, ax = plt.subplots(figsize=(6, 3))
    ax.plot(u0["x"], u0["u"], drawstyle="steps-mid")
    ax.set(xlabel="x", ylabel="u(x, 0)", title="Initial signal (L = 120, Δx = 0.5)")
    fig.tight_layout()
    fig.savefig(FIGURES / "diffusion_initial.png", dpi=150)

    agents = pd.read_csv(DATA / "agents" / "initial.csv")
    fig, ax = plt.subplots(figsize=(6, 3))
    for name, group in agents.groupby("set"):
        ax.scatter(group["r"], group["production"], s=10, label=f"set {name}")
    ax.set(xlabel="growth rate r", ylabel="initial production", title="Initial agents")
    ax.legend()
    fig.tight_layout()
    fig.savefig(FIGURES / "agents_initial.png", dpi=150)

    print(f"wrote figures to {FIGURES}")


if __name__ == "__main__":
    main()
