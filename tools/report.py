"""Summarises a series written by tools/run.py. Per run: the frames between warmup_s and warmup_s + measure_s after
the first frame, the median of the memory samples (one a second from the first frame) in the same window, and the
texture bytes from the run's textures.txt or our bench's run.txt (none: "-"); per config:
the median over its runs of each run's figures. Writes summary.csv, summary.md,
frame_times.png and cpu_gpu_busy.png into the series folder; scaling.png (against object count) replaces both
when every config has params (objects, path).

usage: python tools/report.py results/compare/<series>/<timestamp>
"""
import argparse
import json
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

SERIES_COLORS = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17", "#6a4ce2", "#ec4647"]
TEXT, TEXT_SECONDARY, GRID = "#191919", "#666666", "#e5e5e5"
MB = 1024 * 1024


def measured_frames(run_dir, warmup_s, measure_s):
    frames = pd.read_csv(run_dir / "presentmon.csv")
    t = frames["FrameTime"].cumsum() / 1000
    if t.iloc[-1] < warmup_s + 0.95 * measure_s:
        raise RuntimeError(f"{run_dir}: only {t.iloc[-1]:.1f} s of frames, need {warmup_s + measure_s} s")
    return frames[(t >= warmup_s) & (t < warmup_s + measure_s)]


def window_memory(run_dir, warmup_s, measure_s):
    memory = pd.read_csv(run_dir / "memory.csv").apply(pd.to_numeric, errors="coerce")
    window = memory.iloc[int(warmup_s):int(warmup_s + measure_s)]
    if window.empty:
        window = memory
    total = lambda name: window.filter(like=name).sum(axis=1, min_count=1).median() / MB
    return {"vram_mb": total("Dedicated Usage"), "shared_mb": total("Shared Usage"),
            "ram_mb": total("Working Set - Private")}


def textures_mb(run_dir):
    for path in [run_dir / "textures.txt", *sorted(run_dir.rglob("run.txt"))]:
        if path.exists():
            for line in path.read_text(encoding="utf-8").splitlines():
                key, _, value = line.partition(": ")
                if key == "texture_bytes":
                    return int(value) / MB
    return float("nan")


def run_figures(frames):
    ft = frames["FrameTime"]
    return {"frame_ms": ft.median(), "frame_mean_ms": ft.mean(), "p95_ms": ft.quantile(0.95), "p99_ms": ft.quantile(0.99),
            "cpu_busy_ms": frames["CPUBusy"].median(), "gpu_busy_ms": frames["GPUBusy"].mean(),
            "gpu_busy_median_ms": frames["GPUBusy"].median(),
            "gpu_util": frames["GPUBusy"].sum() / ft.sum(), "latency_ms": frames["DisplayLatency"].median(),
            "present_mode": frames["PresentMode"].mode().iloc[0]}


def load(series_dir):
    series = json.loads((series_dir / "series.json").read_text())
    warmup_s, measure_s = series["settings"]["warmup_s"], series["settings"]["measure_s"]
    runs, frames = [], {}
    for cfg in series["configs"]:
        for run_dir in sorted((series_dir / cfg["name"]).glob("*/run.json")):
            run_dir = run_dir.parent
            f = measured_frames(run_dir, warmup_s, measure_s)
            frames.setdefault(cfg["name"], []).append(f["FrameTime"])
            runs.append({"config": cfg["name"], "run": run_dir.name, **run_figures(f), **window_memory(run_dir, warmup_s, measure_s),
                         "textures_mb": textures_mb(run_dir)})
    return series, pd.DataFrame(runs), {k: pd.concat(v) for k, v in frames.items()}


def summarise(runs, order):
    numeric = runs.drop(columns=["run", "present_mode"]).groupby("config")
    summary = numeric.median()
    summary.insert(0, "runs", numeric.size())
    summary.insert(2, "frame_ms_min", numeric["frame_ms"].min())
    summary.insert(3, "frame_ms_max", numeric["frame_ms"].max())
    summary["fps"] = 1000 / summary["frame_ms"]
    summary["present_mode"] = runs.groupby("config")["present_mode"].agg(lambda m: ", ".join(sorted(set(m))))
    return summary.loc[order]


def markdown(summary, series):
    header = ("| config | runs | frame ms (range) | frame ms (mean) | p95 ms | p99 ms | FPS | CPU busy ms "
              "| GPU busy ms (mean) | GPU busy ms (median) | GPU util "
              "| display latency ms | VRAM MB | shared MB | RAM MB | textures MB | present mode |")
    lines = [f"# {series['name']}", "", f"{series.get('gpu', '')} {series.get('driver', '')}; "
             f"{series['repeats']} repeats; warm-up {series['settings']['warmup_s']} s, "
             f"measured {series['settings']['measure_s']} s; medians over runs", "", header,
             "|" + "---|" * (header.count("|") - 1)]
    for name, r in summary.iterrows():
        lines.append(f"| {name} | {r.runs} | {r.frame_ms:.3f} ({r.frame_ms_min:.3f}-{r.frame_ms_max:.3f}) "
                     f"| {r.frame_mean_ms:.3f} | {r.p95_ms:.3f} | {r.p99_ms:.3f} | {r.fps:.0f} | {r.cpu_busy_ms:.3f} "
                     f"| {r.gpu_busy_ms:.3f} | {r.gpu_busy_median_ms:.3f} "
                     f"| {r.gpu_util:.0%} | {r.latency_ms:.2f} | {r.vram_mb:.0f} | {r.shared_mb:.0f} "
                     f"| {r.ram_mb:.0f} | {'-' if pd.isna(r.textures_mb) else f'{r.textures_mb:.1f}'} "
                     f"| {r.present_mode} |")
    return "\n".join(lines) + "\n"


def style(ax, xlabel):
    ax.set_xlabel(xlabel, color=TEXT_SECONDARY)
    ax.grid(axis="x", color=GRID, linewidth=1)
    ax.set_axisbelow(True)
    ax.tick_params(colors=TEXT_SECONDARY, length=0)
    for side in ("top", "right", "left"):
        ax.spines[side].set_visible(False)
    ax.spines["bottom"].set_color(GRID)


def plot_frame_times(frames, order, path):
    fig, ax = plt.subplots(figsize=(8, 4.5))
    for i, name in enumerate(order):
        ft = frames[name].sort_values()
        ax.plot(ft, [100 * (k + 1) / len(ft) for k in range(len(ft))], color=SERIES_COLORS[i], linewidth=2,
                label=name)
    style(ax, "frame time, ms (all measured frames of all runs)")
    ax.grid(axis="y", color=GRID, linewidth=1)
    ax.set_ylabel("frames at or below, %", color=TEXT_SECONDARY)
    ax.set_xlim(0, max(frames[n].quantile(0.995) for n in order) * 1.1)
    ax.legend(frameon=False, labelcolor=TEXT)
    fig.tight_layout()
    fig.savefig(path, dpi=150)
    plt.close(fig)


def plot_busy(summary, path):
    measures = [("frame_ms", "frame time", "#8c8c8c"), ("cpu_busy_ms", "CPU busy", SERIES_COLORS[5]),
                ("gpu_busy_ms", "GPU busy (mean)", SERIES_COLORS[6])]
    fig, ax = plt.subplots(figsize=(8, 1.2 + 0.9 * len(summary)))
    height = 0.8 / len(measures)
    for j, (column, label, color) in enumerate(measures):
        y = [i + (j - 1) * height for i in range(len(summary))]
        ax.barh(y, summary[column], height=height * 0.85, color=color, label=label)
        for yi, v in zip(y, summary[column]):
            ax.text(v, yi, f" {v:.2f}", va="center", color=TEXT, fontsize=8)
    ax.set_yticks(range(len(summary)), summary.index, color=TEXT)
    ax.invert_yaxis()
    style(ax, "ms (frame time, CPU busy: median)")
    ax.legend(frameon=False, labelcolor=TEXT, ncols=3, loc="lower center", bbox_to_anchor=(0.5, 1))
    fig.tight_layout()
    fig.savefig(path, dpi=150)
    plt.close(fig)


def plot_scaling(summary, configs, path):
    params = pd.DataFrame([{"config": c["name"], "engine": c["engine"], **c["params"]} for c in configs])
    data = params.join(summary, on="config").sort_values("objects")
    engines = list(dict.fromkeys(params["engine"]))
    paths = list(dict.fromkeys(params["path"]))
    measures = [("frame_ms", "frame time, ms (median)"), ("cpu_busy_ms", "CPU busy, ms (median)"),
                ("gpu_busy_ms", "GPU busy, ms (mean)")]
    fig, axes = plt.subplots(1, len(measures), figsize=(12, 4.2), sharex=True)
    for ax, (column, title) in zip(axes, measures):
        for i, engine in enumerate(engines):
            for j, draw_path in enumerate(paths):
                line = data[(data["engine"] == engine) & (data["path"] == draw_path)]
                ax.plot(line["objects"], line[column], color=SERIES_COLORS[i], linestyle=["-", "--"][j],
                        linewidth=2, marker="o", markersize=6, label=f"{engine}, {draw_path}")
        ax.set_xscale("log")
        ax.set_xticks(sorted(params["objects"].unique()), [f"{n:,}" for n in sorted(params["objects"].unique())])
        ax.minorticks_off()
        ax.set_ylim(bottom=0)
        ax.set_title(title, color=TEXT, fontsize=10, loc="left")
        style(ax, "objects")
        ax.grid(axis="y", color=GRID, linewidth=1)
    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(handles, labels, frameon=False, labelcolor=TEXT, ncols=len(labels), loc="upper center")
    fig.tight_layout(rect=(0, 0, 1, 0.92))
    fig.savefig(path, dpi=150)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("series_dir", type=Path)
    series_dir = parser.parse_args().series_dir

    series, runs, frames = load(series_dir)
    order = [c["name"] for c in series["configs"] if c["name"] in frames]
    summary = summarise(runs, order)
    runs.to_csv(series_dir / "runs.csv", index=False, float_format="%.4f")
    summary.to_csv(series_dir / "summary.csv", float_format="%.4f")
    (series_dir / "summary.md").write_text(markdown(summary, series), encoding="utf-8")
    if all("params" in c for c in series["configs"]):
        plot_scaling(summary, series["configs"], series_dir / "scaling.png")
    else:
        plot_frame_times(frames, order, series_dir / "frame_times.png")
        plot_busy(summary, series_dir / "cpu_gpu_busy.png")
    print((series_dir / "summary.md").read_text(encoding="utf-8"))


if __name__ == "__main__":
    main()
