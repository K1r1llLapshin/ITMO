import csv
from pathlib import Path
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


BASE_DIR = Path(__file__).resolve().parent
RESULTS_DIR = BASE_DIR / "results"

THRESHOLD_XTICKS = [4, 8, 16, 24, 32, 40, 48, 56, 64]
TYPE_XTICKS = [1, 10, 100, 1_000, 10_000, 100_000, 1_000_000]
TYPE_XTICK_LABELS = ["1", "10", "100", "1k", "10k", "100k", "1M"]

TYPE_SERIES = [
    ("random_custom_us", "Случайные", "tab:blue", "-", "o"),
    ("sorted_custom_us", "Отсортированные", "tab:green", "-", "s"),
    ("reverse_custom_us", "Обратный порядок", "tab:red", "--", "^"),
    ("duplicates_custom_us", "Много дубликатов", "tab:purple", "--", "D"),
]

BUILD_INFO = (
    "MSVC Release x64, C++20; таймер QueryPerformanceCounter; "
    "порог — 1000 копий, медиана 9 замеров; "
    "типы — 4 распределения, n = 1..1'000'000, медиана 5 наборов"
)


def standard_key(key):
    """random_custom_us -> random_std_us."""
    return key.replace("_custom_us", "_std_us")


def load_threshold_data(path):
    columns = {
        "n": [],
        "quicksort_us": [],
        "insertion_us": [],
    }

    with path.open(newline="", encoding="utf-8") as file:
        reader = csv.DictReader(file)
        missing = [
            key for key in columns
            if key not in (reader.fieldnames or [])
        ]
        if missing:
            raise SystemExit(
                f"{path.name}: нет колонок {missing}. "
                f"Есть: {reader.fieldnames}. "
                "Пересоберите benchmark.cpp из актуальной версии."
            )
        for row in reader:
            columns["n"].append(int(row["n"]))
            columns["quicksort_us"].append(float(row["quicksort_us"]))
            columns["insertion_us"].append(float(row["insertion_us"]))

    if not columns["n"]:
        raise SystemExit(f"{path.name}: файл пуст")

    order = sorted(
        range(len(columns["n"])),
        key=lambda index: columns["n"][index],
    )
    for key in columns:
        columns[key] = [columns[key][index] for index in order]

    return columns


def load_types_data(path):
    sizes = []
    custom_keys = [key for key, *_ in TYPE_SERIES]
    std_keys = [standard_key(key) for key in custom_keys]
    columns = {key: [] for key in custom_keys + std_keys}

    with path.open(newline="", encoding="utf-8") as file:
        reader = csv.DictReader(file)
        missing = [
            key for key in columns
            if key not in (reader.fieldnames or [])
        ]
        if missing:
            raise SystemExit(
                f"{path.name}: нет колонок {missing}. "
                f"Есть: {reader.fieldnames}. "
                "Пересоберите types_test.cpp из актуальной версии."
            )
        for row in reader:
            sizes.append(int(row["n"]))
            for key in columns:
                columns[key].append(float(row[key]))

    order = sorted(range(len(sizes)), key=lambda index: sizes[index])
    sizes = [sizes[index] for index in order]
    for key in columns:
        columns[key] = [columns[key][index] for index in order]

    return sizes, columns


def load_chosen_threshold(path, sizes, quicksort_times, insertion_times):
    if path.exists():
        text = path.read_text(encoding="utf-8").strip()
        if text:
            try:
                value = int(text)
            except ValueError:
                value = None
            if value in sizes:
                return value

    best_size = sizes[0]
    for size, quicksort_us, insertion_us in zip(
        sizes, quicksort_times, insertion_times
    ):
        if insertion_us <= quicksort_us:
            best_size = size

    return best_size


def draw_threshold_panel(ax, data, chosen_threshold):
    sizes = data["n"]
    quicksort_times = data["quicksort_us"]
    insertion_times = data["insertion_us"]

    ax.plot(
        sizes,
        quicksort_times,
        color="tab:blue",
        marker="o",
        markersize=2.8,
        linewidth=1.8,
        label="QuickSort",
        zorder=3,
    )
    ax.plot(
        sizes,
        insertion_times,
        color="tab:orange",
        marker="s",
        markersize=2.8,
        linewidth=1.8,
        label="InsertionSort",
        zorder=3,
    )

    if chosen_threshold in sizes:
        chosen_index = sizes.index(chosen_threshold)
        ax.scatter(
            [chosen_threshold],
            [quicksort_times[chosen_index]],
            color="tab:red",
            edgecolors="white",
            linewidths=0.8,
            s=55,
            zorder=6,
            label=f"Выбранный порог {chosen_threshold}",
        )
        ax.scatter(
            [chosen_threshold],
            [insertion_times[chosen_index]],
            color="tab:red",
            edgecolors="white",
            linewidths=0.8,
            s=55,
            zorder=6,
        )

    ax.set_xlim(sizes[0], sizes[-1])
    ax.set_xticks(THRESHOLD_XTICKS)

    max_time = max(max(quicksort_times), max(insertion_times))
    ax.set_ylim(0, max_time * 1.12)

    ax.set_xlabel(
        "Размер массива n (худший случай для InsertionSort)"
    )
    ax.set_ylabel("Время, мкс")
    ax.set_title(
        "1. Поиск порога: QuickSort и InsertionSort"
    )
    ax.grid(True, alpha=0.30)
    ax.legend(loc="best", fontsize=8, framealpha=0.9)


def plot_series_on_log_axes(ax, sizes, values, **kwargs):
    """Рисует точки n >= 2: при n = 1 время равно нулю."""
    points = [
        (size, value)
        for size, value in zip(sizes, values)
        if size >= 2 and value > 0
    ]
    if not points:
        return
    xs, ys = zip(*points)
    ax.plot(xs, ys, **kwargs)


def setup_log_type_axis(ax):
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlim(1, 1_000_000)
    ax.set_xticks(TYPE_XTICKS)
    ax.set_xticklabels(TYPE_XTICK_LABELS)
    ax.grid(True, which="both", alpha=0.25)
    ax.set_xlabel("Размер массива n (логарифмическая шкала)")
    ax.set_ylabel("Время, мкс (логарифмическая шкала)")


def draw_types_panel(ax, sizes, columns, chosen_threshold):
    for key, label, color, linestyle, marker in TYPE_SERIES:
        plot_series_on_log_axes(
            ax,
            sizes,
            columns[key],
            color=color,
            linestyle=linestyle,
            marker=marker,
            markersize=3.0,
            linewidth=1.6,
            label=f"QuickSort: {label}",
        )

    setup_log_type_axis(ax)
    ax.set_title(
        f"2. QuickSort на разных типах данных (порог {chosen_threshold})"
    )
    ax.legend(loc="upper left", fontsize=7, framealpha=0.9, ncol=2)


def draw_comparison_panel(ax, sizes, columns, series):
    key, label, color, _linestyle, _marker = series

    plot_series_on_log_axes(
        ax,
        sizes,
        columns[key],
        color=color,
        linestyle="-",
        marker="o",
        markersize=2.7,
        linewidth=1.7,
        label="QuickSort",
    )
    plot_series_on_log_axes(
        ax,
        sizes,
        columns[standard_key(key)],
        color=color,
        linestyle="--",
        marker="s",
        markersize=2.7,
        linewidth=1.7,
        label="std::sort",
    )

    setup_log_type_axis(ax)
    ax.set_title(label)
    ax.legend(loc="upper left", fontsize=8, framealpha=0.9)


def draw_comparison_figure(sizes, columns, output_path):
    fig, axes = plt.subplots(
        2,
        2,
        figsize=(12.0, 9.0),
        sharex=True,
    )

    for ax, series in zip(axes.flat, TYPE_SERIES):
        draw_comparison_panel(ax, sizes, columns, series)

    fig.suptitle(
        "Сравнение QuickSort и std::sort",
        fontsize=16,
        fontweight="bold",
    )
    fig.text(
        0.5,
        0.008,
        "Меньше — лучше; обе оси логарифмические. "
        "Для n = 1 сортировка не выполняет работы.",
        ha="center",
        fontsize=8,
        color="0.35",
    )
    fig.tight_layout(rect=(0, 0.025, 1, 0.955))
    fig.savefig(output_path, dpi=160)
    plt.close(fig)


def main():
    RESULTS_DIR.mkdir(exist_ok=True)

    benchmark_path = RESULTS_DIR / "benchmark.csv"
    types_path = RESULTS_DIR / "benchmark_types.csv"
    threshold_path = RESULTS_DIR / "threshold.txt"

    if not benchmark_path.exists():
        raise SystemExit(
            f"Нет файла {benchmark_path}. Запустите benchmark.exe"
        )
    if not types_path.exists():
        raise SystemExit(
            f"Нет файла {types_path}. Запустите types_test.exe"
        )

    threshold_data = load_threshold_data(benchmark_path)
    type_sizes, type_columns = load_types_data(types_path)

    sizes = threshold_data["n"]
    chosen_threshold = load_chosen_threshold(
        threshold_path,
        sizes,
        threshold_data["quicksort_us"],
        threshold_data["insertion_us"],
    )

    fig, (threshold_ax, types_ax) = plt.subplots(
        2,
        1,
        figsize=(10.5, 12.0),
        gridspec_kw={"height_ratios": [1.0, 1.05]},
    )

    draw_threshold_panel(threshold_ax, threshold_data, chosen_threshold)
    draw_types_panel(types_ax, type_sizes, type_columns, chosen_threshold)

    output_path = RESULTS_DIR / "quick_sort_results.png"
    fig.savefig(output_path, dpi=160)
    plt.close(fig)

    comparison_path = RESULTS_DIR / "quick_sort_vs_std.png"
    draw_comparison_figure(type_sizes, type_columns, comparison_path)

    chosen_index = sizes.index(chosen_threshold)
    chosen_quicksort = threshold_data["quicksort_us"][chosen_index]
    chosen_insertion = threshold_data["insertion_us"][chosen_index]

    print(
        f"Порог {chosen_threshold}: "
        f"QuickSort {chosen_quicksort:.3f} мкс, "
        f"InsertionSort {chosen_insertion:.3f} мкс"
    )
    print(f"Сохранено: {output_path}")
    print(f"Сохранено: {comparison_path}")


if __name__ == "__main__":
    main()
