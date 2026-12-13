from __future__ import annotations

import argparse
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
import pandas as pd
from matplotlib.axes import Axes
from matplotlib.ticker import MaxNLocator

PREFERRED_SPECS = ["1d6", "2d6", "3d6", "1d10", "2d10", "3d10"]
EMP_COLOR = "#1f77b4"
THEORY_COLOR = "#d62728"

plt.rcParams.update(
    {
        "font.family": "DejaVu Sans",
        "axes.unicode_minus": False,
        "axes.titlesize": 11,
        "axes.labelsize": 9,
        "axes.grid": True,
        "grid.color": "#cccccc",
        "grid.alpha": 0.45,
        "legend.fontsize": 8,
        "xtick.labelsize": 8,
        "ytick.labelsize": 8,
        "figure.facecolor": "white",
        "savefig.facecolor": "white",
    }
)


def find_data_dir(explicit: str | None) -> Path:
    """Ищет папку с dist_*.csv рядом со скриптом и в типичных местах сборки."""
    here = Path(__file__).resolve().parent
    candidates: list[Path] = []

    if explicit:
        candidates.append(Path(explicit))

    candidates.extend(
        [
            here / "data",
            here / "Dice" / "data",
            here / "Dice" / "x64" / "Debug" / "data",
            here / "Dice" / "x64" / "Release" / "data",
            Path.cwd() / "data",
            Path.cwd() / "Dice" / "data",
        ]
    )

    checked: set[Path] = set()
    for candidate in candidates:
        resolved = candidate.resolve()
        if resolved in checked:
            continue
        checked.add(resolved)
        if resolved.is_dir() and any(resolved.glob("dist_*.csv")):
            return resolved

    print("Не найдена папка с dist_*.csv.")
    print("Укажи её явно, например:")
    print(r'  python plot_dice.py --data "C:\path\to\data"')
    sys.exit(1)


def discover_specs(data_dir: Path) -> list[str]:
    available = {path.stem[len("dist_"):] for path in data_dir.glob("dist_*.csv")}
    ordered = [spec for spec in PREFERRED_SPECS if spec in available]
    ordered.extend(sorted(available.difference(ordered)))
    return ordered


def read_table(path: Path) -> pd.DataFrame:
    return pd.read_csv(path, sep=";", encoding="utf-8")


def plot_distribution(
    ax: Axes, dist: pd.DataFrame, spec: str, title: str | None = None
) -> None:
    sums = dist["Sum"].to_numpy()

    ax.plot(
        sums,
        dist["Frequency"],
        color=EMP_COLOR,
        lw=1.8,
        marker="o",
        ms=4,
        label="Эксперимент",
    )
    ax.plot(
        sums,
        dist["Theoretical_Frequency"],
        color=THEORY_COLOR,
        lw=1.5,
        ls="--",
        marker="s",
        ms=3.5,
        label="Теория",
    )

    ax.set_title(title or f"Распределение {spec}")
    ax.set_xlabel("Сумма")
    ax.set_ylabel("Вероятность")
    ax.xaxis.set_major_locator(MaxNLocator(integer=True, nbins=10))
    ax.margins(x=0.02)

    upper = max(
        float(dist["Frequency"].max()),
        float(dist["Theoretical_Frequency"].max()),
    )
    ax.set_ylim(0, upper * 1.18)
    ax.legend(loc="best")


def make_overview(specs: list[str], data: dict[str, pd.DataFrame], path: Path) -> None:
    columns = 3
    rows = (len(specs) + columns - 1) // columns
    fig, axes = plt.subplots(
        rows, columns, figsize=(15, 4.4 * rows), constrained_layout=True
    )
    axes = axes.ravel()

    for axis, spec in zip(axes, specs):
        plot_distribution(axis, data[spec], spec)

    for axis in axes[len(specs):]:
        axis.set_visible(False)

    fig.suptitle(
        "Распределения вероятностей: эксперимент и теория",
        fontsize=15,
        fontweight="bold",
    )
    fig.savefig(path, dpi=180, bbox_inches="tight")
    plt.close(fig)


def make_spec_chart(spec: str, dist: pd.DataFrame, path: Path) -> None:
    trials = int(dist["Count"].sum())
    title = f"Распределение {spec} — {trials:,} бросков".replace(",", " ")

    fig, ax = plt.subplots(figsize=(9, 5.5), constrained_layout=True)
    plot_distribution(ax, dist, spec, title)
    fig.savefig(path, dpi=180, bbox_inches="tight")
    plt.close(fig)


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Строит графики распределения вероятностей для лабораторной Dice."
    )
    parser.add_argument("--data", help="папка с dist_*.csv")
    parser.add_argument("--out", help="папка для сохранения графиков")
    args = parser.parse_args()

    data_dir = find_data_dir(args.data)
    out_dir = Path(args.out).resolve() if args.out else data_dir / "charts"
    out_dir.mkdir(parents=True, exist_ok=True)

    specs = discover_specs(data_dir)
    if not specs:
        print("В папке нет файлов dist_*.csv.")
        return 1

    data = {spec: read_table(data_dir / f"dist_{spec}.csv") for spec in specs}

    print(f"Данные:      {data_dir}")
    print(f"Графики:     {out_dir}")
    print(f"Спецификации: {', '.join(specs)}")
    print()

    overview_path = out_dir / "distributions.png"
    make_overview(specs, data, overview_path)
    print(f"  {overview_path.name}")

    for spec in specs:
        path = out_dir / f"distribution_{spec}.png"
        make_spec_chart(spec, data[spec], path)
        print(f"  {path.name}")

    print()
    print("Готово.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
