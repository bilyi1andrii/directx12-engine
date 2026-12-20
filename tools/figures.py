"""Draws the comparison figures from the step-7 series: Sponza median frame time (ours against MiniEngine) and
the cube grid's median frame time (D3D11 against D3D12). Reads what tools/report.py reads.

usage: python tools/figures.py [--sponza DIR] [--grid DIR] [--out DIR]

Defaults: the newest results/sponza/<timestamp> and results/grid/<timestamp>; writes sponza.png and grid.png into
results/figures.
"""
import argparse
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import report

ROOT = Path(__file__).resolve().parent.parent
RESULTS = ROOT / "results"

SERIES_COLORS = ["#257de0", "#f47230", "#00b894", "#f2a600"]
TEXT, TEXT_SECONDARY, GRID = "#191919", "#666666", "#e5e5e5"

ENGINES = {
    "dx12": ("Ours (D3D12)", SERIES_COLORS[0]),
    "miniengine-matched": ("MiniEngine, matched", SERIES_COLORS[2]),
    "miniengine-default": ("MiniEngine, default", SERIES_COLORS[3]),
}
GRID_ENGINES = {"dx11": ("D3D11 (DX11 engine)", SERIES_COLORS[1]), "dx12": ("D3D12 (ours)", SERIES_COLORS[0])}
DPI = 200
FIGURE_SIZE = (11, 5)


def newest(series):
    folders = sorted(p for p in (RESULTS / series).iterdir() if (p / "series.json").exists())
    if not folders:
        raise SystemExit(f"no series in {RESULTS / series}")
    return folders[-1]


def summary_of(series_dir):
    series, runs = report.load(series_dir)
    order = [c["name"] for c in series["configs"] if c["name"] in set(runs["config"])]
    return series, report.summarise(runs, order)


def style_axes(ax, value_axis):
    ax.grid(False)
    ax.tick_params(colors=TEXT_SECONDARY, length=0)
    for side in ("top", "right", "left", "bottom"):
        ax.spines[side].set_visible(False)
    ax.spines["bottom" if value_axis == "y" else "left"].set_visible(True)
    ax.spines["bottom" if value_axis == "y" else "left"].set_color("#c2c2c2")


def titles(fig, title, subtitle):
    fig.text(0.015, 0.95, title, color=TEXT, fontsize=18, va="top")
    fig.text(0.015, 0.87, subtitle, color=TEXT_SECONDARY, fontsize=12, va="top")


def save(fig, path):
    fig.tight_layout(rect=(0, 0, 1, 0.82))
    fig.savefig(path, dpi=DPI)
    plt.close(fig)


def sponza_figure(series_dir, path):
    _, summary = summary_of(series_dir)
    configs = [c for c in ENGINES if c in summary.index]
    values = summary.loc[configs, "frame_ms"]
    top = values.max()
    fig, ax = plt.subplots(figsize=FIGURE_SIZE)
    ax.barh(range(len(configs)), values, height=0.5, color=[ENGINES[c][1] for c in configs])
    for i, c in enumerate(configs):
        ax.text(values[c] + 0.01 * top, i, f"{values[c]:.2f} ms", va="center", color=TEXT, fontsize=12)
        ax.text(values[c] + 0.13 * top, i, f"p99 {summary.loc[c, 'p99_ms']:.2f}", va="center",
                color=TEXT_SECONDARY, fontsize=10)
    ax.set_yticks(range(len(configs)), [ENGINES[c][0] for c in configs], color=TEXT, fontsize=12)
    ax.invert_yaxis()
    ax.set_xlim(0, top * 1.3)
    ax.set_xticks([])
    style_axes(ax, "x")
    titles(fig, "Sponza at 2560×1440", "Median time per frame in milliseconds. Shorter bars are faster.")
    save(fig, path)


def grid_figure(series_dir, path):
    series, summary = summary_of(series_dir)
    params = {c["name"]: c for c in series["configs"]}
    cases = sorted({(params[n]["params"]["objects"], params[n]["params"]["path"]) for n in summary.index},
                   key=lambda case: (case[0], case[1] != "instanced"))
    config = {(p["params"]["objects"], p["params"]["path"], p["engine"]): n for n, p in params.items()}
    ms = {(o, p, e): summary.loc[config[(o, p, e)], "frame_ms"] for o, p in cases for e in GRID_ENGINES}
    top = max(ms.values())
    fig, ax = plt.subplots(figsize=FIGURE_SIZE)
    width = 0.36
    for j, (engine, (label, color)) in enumerate(GRID_ENGINES.items()):
        xs = [i + (j - 0.5) * width for i in range(len(cases))]
        values = [ms[(o, p, engine)] for o, p in cases]
        ax.bar(xs, values, width=width * 0.92, color=color, label=label)
        for x, v in zip(xs, values):
            ax.text(x, v + 0.01 * top, f"{v:.2f}", ha="center", va="bottom", color=TEXT, fontsize=11)
    ax.set_xticks(range(len(cases)), [f"{o // 1000}k cubes, {p}" for o, p in cases], color=TEXT, fontsize=11)
    ax.set_ylim(0, top * 1.12)
    ax.set_yticks([])
    style_axes(ax, "y")
    ax.legend(frameon=False, labelcolor=TEXT, fontsize=11, loc="upper left")
    titles(fig, "Cube grid in D3D11 and D3D12", "Median time per frame in milliseconds. Shorter bars are faster.")
    save(fig, path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--sponza", type=Path)
    parser.add_argument("--grid", type=Path)
    parser.add_argument("--out", type=Path, default=RESULTS / "figures")
    args = parser.parse_args()

    sponza_dir = args.sponza or newest("sponza")
    grid_dir = args.grid or newest("grid")
    args.out.mkdir(parents=True, exist_ok=True)
    sponza_figure(sponza_dir, args.out / "sponza.png")
    grid_figure(grid_dir, args.out / "grid.png")
    print(f"{args.out}: sponza.png ({sponza_dir.name}), grid.png ({grid_dir.name})")


if __name__ == "__main__":
    main()
