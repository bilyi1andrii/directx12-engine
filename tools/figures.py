"""Draws the comparison figures from the newest benchmark series: Sponza frame times of our engine and MiniEngine,
and cube-grid frame times of D3D11 and D3D12. Writes them into results/figures.
"""
import argparse
from pathlib import Path

import matplotlib.pyplot as plt

import report

RESULTS = Path(__file__).resolve().parent.parent / "results"
TEXT, TEXT_SECONDARY, AXIS = "#191919", "#666666", "#c2c2c2"
BLUE, ORANGE, AQUA, YELLOW = "#257de0", "#f47230", "#00b894", "#f2a600"
SPONZA_ENGINES = {"dx12": ("Ours (D3D12)", BLUE), "miniengine-matched": ("MiniEngine, matched", AQUA),
                  "miniengine-default": ("MiniEngine, default", YELLOW)}
GRID_ENGINES = {"dx11": ("D3D11 (DX11 engine)", ORANGE), "dx12": ("D3D12 (ours)", BLUE)}
SUBTITLE = "Median time per frame in milliseconds. Shorter bars are faster."
FIGURE_SIZE = (11, 5)
DPI = 200


def newest(series):
    folders = sorted(p for p in (RESULTS / series).iterdir() if (p / "series.json").exists())
    if not folders:
        raise SystemExit(f"no series in {RESULTS / series}")
    return folders[-1]


def summary_of(series_dir):
    series, runs = report.load(series_dir)
    return series, report.summarise(series, runs)


def style_axes(ax, baseline):
    ax.tick_params(colors=TEXT_SECONDARY, length=0)
    for side, spine in ax.spines.items():
        spine.set_visible(side == baseline)
        spine.set_color(AXIS)


def save(fig, title, path):
    fig.text(0.015, 0.95, title, color=TEXT, fontsize=18, va="top")
    fig.text(0.015, 0.87, SUBTITLE, color=TEXT_SECONDARY, fontsize=12, va="top")
    fig.tight_layout(rect=(0, 0, 1, 0.82))
    fig.savefig(path, dpi=DPI)
    plt.close(fig)


def sponza_figure(series_dir, path):
    _, summary = summary_of(series_dir)
    configs = [c for c in SPONZA_ENGINES if c in summary.index]
    values = summary.loc[configs, "frame_ms"]
    top = values.max()
    fig, ax = plt.subplots(figsize=FIGURE_SIZE)
    ax.barh(range(len(configs)), values, height=0.5, color=[SPONZA_ENGINES[c][1] for c in configs])
    for i, config in enumerate(configs):
        ax.text(values[config] + 0.01 * top, i, f"{values[config]:.2f} ms", va="center", color=TEXT, fontsize=12)
        ax.text(values[config] + 0.13 * top, i, f"p99 {summary.loc[config, 'p99_ms']:.2f}", va="center",
                color=TEXT_SECONDARY, fontsize=10)
    ax.set_yticks(range(len(configs)), [SPONZA_ENGINES[c][0] for c in configs], color=TEXT, fontsize=12)
    ax.invert_yaxis()
    ax.set_xlim(0, top * 1.3)
    ax.set_xticks([])
    style_axes(ax, "left")
    save(fig, "Sponza at 2560×1440", path)


def grid_frame_ms(series_dir):
    series, summary = summary_of(series_dir)
    frame_ms = {}
    for cfg in series["configs"]:
        case = (cfg["params"]["objects"], cfg["params"]["path"])
        frame_ms.setdefault(case, {})[cfg["engine"]] = summary.loc[cfg["name"], "frame_ms"]
    return frame_ms


def grid_figure(series_dir, path):
    frame_ms = grid_frame_ms(series_dir)
    top = max(ms for engines in frame_ms.values() for ms in engines.values())
    fig, ax = plt.subplots(figsize=FIGURE_SIZE)
    width = 0.36
    for j, (engine, (label, color)) in enumerate(GRID_ENGINES.items()):
        xs = [i + (j - 0.5) * width for i in range(len(frame_ms))]
        values = [engines[engine] for engines in frame_ms.values()]
        ax.bar(xs, values, width=width * 0.92, color=color, label=label)
        for x, value in zip(xs, values, strict=True):
            ax.text(x, value + 0.01 * top, f"{value:.2f}", ha="center", va="bottom", color=TEXT, fontsize=11)
    ax.set_xticks(range(len(frame_ms)), [f"{objects // 1000}k cubes, {draw_path}" for objects, draw_path in frame_ms],
                  color=TEXT, fontsize=11)
    ax.set_ylim(0, top * 1.12)
    ax.set_yticks([])
    style_axes(ax, "bottom")
    ax.legend(frameon=False, labelcolor=TEXT, fontsize=11, loc="upper left")
    save(fig, "Cube grid in D3D11 and D3D12", path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sponza", type=Path, help="a Sponza series folder (default: the newest)")
    parser.add_argument("--grid", type=Path, help="a cube-grid series folder (default: the newest)")
    parser.add_argument("--out", type=Path, default=RESULTS / "figures")
    args = parser.parse_args()

    plt.switch_backend("Agg")
    sponza_dir, grid_dir = args.sponza or newest("sponza"), args.grid or newest("grid")
    args.out.mkdir(parents=True, exist_ok=True)
    sponza_figure(sponza_dir, args.out / "sponza.png")
    grid_figure(grid_dir, args.out / "grid.png")
    print(f"{args.out}: sponza.png ({sponza_dir.name}), grid.png ({grid_dir.name})")


if __name__ == "__main__":
    main()
