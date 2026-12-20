"""Draws the comparison figures from the step-7 series: Sponza median frame time (ours against MiniEngine, optionally
DX11) and the cube grid's median frame time (D3D11 against D3D12). Reads what tools/report.py reads.

usage: python tools/figures.py [--sponza DIR] [--grid DIR] [--with-dx11] [--out DIR]

Defaults: the newest results/compare/sponza/<timestamp> and results/compare/grid/<timestamp>; writes sponza.png and
grid.png into results/compare/figures, and screenshots.png from the PNGs in the newest
results/compare/screenshots/sponza/<timestamp> (one per config, named like it).
"""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import report

ROOT = Path(__file__).resolve().parent.parent
COMPARE = ROOT / "results" / "compare"

SERIES_COLORS = ["#257de0", "#f47230", "#00b894", "#f2a600"]
TEXT, TEXT_SECONDARY, GRID = "#191919", "#666666", "#e5e5e5"

ENGINES = {
    "dx12": ("Ours (D3D12)", SERIES_COLORS[0]),
    "dx11": ("DX11 engine (D3D11)", SERIES_COLORS[1]),
    "miniengine-matched": ("MiniEngine, matched", SERIES_COLORS[2]),
    "miniengine-default": ("MiniEngine, default", SERIES_COLORS[3]),
}
GRID_ENGINES = {"dx11": ("D3D11 (DX11 engine)", SERIES_COLORS[1]), "dx12": ("D3D12 (ours)", SERIES_COLORS[0])}
DPI = 200
FIGURE_SIZE = (11, 4.6)


def newest(series):
    folders = sorted(p for p in (COMPARE / series).iterdir() if (p / "series.json").exists())
    if not folders:
        raise SystemExit(f"no series in {COMPARE / series}")
    return folders[-1]


def newest_shots(series):
    root = COMPARE / "screenshots" / series
    folders = sorted(p for p in root.iterdir() if p.is_dir()) if root.exists() else []
    return folders[-1] if folders else None


def summary_of(series_dir):
    series, runs = report.load(series_dir)
    order = [c["name"] for c in series["configs"] if c["name"] in set(runs["config"])]
    return series, report.summarise(runs, order)


def style_axes(ax, value_axis):
    ax.grid(axis=value_axis, color=GRID, linewidth=1)
    ax.set_axisbelow(True)
    ax.tick_params(colors=TEXT_SECONDARY, length=0)
    for side in ("top", "right", "left", "bottom"):
        ax.spines[side].set_visible(False)
    ax.spines["bottom" if value_axis == "y" else "left"].set_visible(True)
    ax.spines["bottom" if value_axis == "y" else "left"].set_color("#c2c2c2")


def sponza_figure(series_dir, with_dx11, path):
    _, summary = summary_of(series_dir)
    configs = [c for c in ENGINES if c in summary.index and (with_dx11 or c != "dx11")]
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
    ax.grid(False)
    ax.set_title("Sponza at 2560×1440: median frame time, lower is better", color=TEXT, fontsize=14, loc="left")
    fig.tight_layout()
    fig.savefig(path, dpi=DPI)
    plt.close(fig)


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
    ax.set_xticks(range(len(cases)),
                  [f"{o // 1000}k cubes, {p}" for o, p in cases], color=TEXT, fontsize=11)
    ax.set_ylim(0, top * 1.12)
    ax.set_yticks([])
    style_axes(ax, "y")
    ax.grid(False)
    ax.legend(frameon=False, labelcolor=TEXT, fontsize=11, loc="upper left")
    ax.set_title("Cube grid, D3D11 against D3D12: median frame time in ms, lower is better", color=TEXT,
                 fontsize=14, loc="left")
    fig.tight_layout()
    fig.savefig(path, dpi=DPI)
    plt.close(fig)

SHOTS = {"dx12": "Ours (D3D12)", "dx11": "DX11 engine (D3D11)", "miniengine-matched": "MiniEngine, matched",
         "miniengine-default": "MiniEngine, default"}


def screenshots_figure(shots_dir, path):
    names = [n for n in SHOTS if (shots_dir / f"{n}.png").exists()]
    columns = 2
    rows = (len(names) + columns - 1) // columns
    fig, axes = plt.subplots(rows, columns, figsize=(14, 4.3 * rows), squeeze=False)
    for ax in axes.flat:
        ax.axis("off")
    for ax, name in zip(axes.flat, names):
        ax.imshow(plt.imread(shots_dir / f"{name}.png"))
        ax.set_title(SHOTS[name], color=TEXT, fontsize=12, loc="left")
    fig.tight_layout()
    fig.savefig(path, dpi=150)
    plt.close(fig)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--sponza", type=Path)
    parser.add_argument("--grid", type=Path)
    parser.add_argument("--shots", type=Path, help="a results/compare/screenshots/<series>/<timestamp> folder")
    parser.add_argument("--with-dx11", action="store_true", help="add DX11 to the Sponza figure")
    parser.add_argument("--out", type=Path, default=COMPARE / "figures")
    args = parser.parse_args()

    sponza_dir = args.sponza or newest("sponza")
    grid_dir = args.grid or newest("grid")
    args.out.mkdir(parents=True, exist_ok=True)
    sponza_figure(sponza_dir, args.with_dx11, args.out / "sponza.png")
    grid_figure(grid_dir, args.out / "grid.png")
    shots_dir = args.shots or newest_shots("sponza")
    if shots_dir:
        screenshots_figure(shots_dir, args.out / "screenshots.png")
    (args.out / "sources.json").write_text(json.dumps({"sponza": str(sponza_dir), "grid": str(grid_dir), "screenshots": str(shots_dir)}, indent=2))
    print(f"{args.out}: sponza.png ({sponza_dir.name}), grid.png ({grid_dir.name})")


if __name__ == "__main__":
    main()
