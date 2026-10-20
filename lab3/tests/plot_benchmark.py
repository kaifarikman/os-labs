#!/usr/bin/env python3
"""Строит графики ускорения и эффективности по results/benchmark.csv (нужен matplotlib)."""
import csv
from pathlib import Path

import matplotlib

matplotlib.use('Agg')
import matplotlib.pyplot as plt

RESULTS = Path(__file__).resolve().parent.parent / 'results'
THREADS = (1, 2, 4, 8)
SERIES = ((256, '#2a78d6', 'o'), (1024, '#eb6834', 's'), (2048, '#1baf7a', '^'))
INK, MUTED, GRID = '#0b0b0b', '#52514e', '#e4e3df'

rows = list(csv.DictReader((RESULTS / 'benchmark.csv').open()))


def values(size, window, column):
    found = {int(r['threads']): float(r[column]) for r in rows
             if int(r['size']) == size and int(r['window']) == window}
    return [found[t] for t in THREADS]


def label_positions(points, gap):
    """Разводит подписи у правого края, чтобы близкие значения не накладывались."""
    order = sorted(range(len(points)), key=points.__getitem__)
    placed = list(points)
    for before, after in zip(order, order[1:]):
        placed[after] = max(placed[after], placed[before] + gap)
    return placed


def plot(column, title, ylabel, limit, ticks, ideal, name):
    figure, axes = plt.subplots(1, 2, figsize=(8.2, 3.9), sharey=True, dpi=200)
    for axis, window in zip(axes, (3, 7)):
        axis.plot(THREADS, [ideal(t) for t in THREADS], color=MUTED, lw=1.2, ls='--',
                  label='идеал', zorder=1)
        ends = []
        for size, color, marker in SERIES:
            data = values(size, window, column)
            axis.plot(THREADS, data, color=color, marker=marker, ms=6, lw=2,
                      markeredgecolor='white', markeredgewidth=1, label=f'{size}×{size}', zorder=3)
            ends.append(data[-1])
        gap = limit * 0.065
        for (size, _, _), value, y in zip(SERIES, ends, label_positions(ends, gap)):
            axis.annotate(f'{size}: {value:.2f}'.replace('.', ','), (8, y), xytext=(7, 0),
                          textcoords='offset points', va='center', fontsize=8, color=INK,
                          annotation_clip=False)
        axis.set_title(f'Окно {window}×{window}', fontsize=10, color=INK)
        axis.set_xlabel('Потоки', fontsize=9, color=MUTED)
        axis.set_xticks(THREADS)
        axis.set_xlim(0.7, 8.2)
        axis.set_ylim(0, limit)
        axis.set_yticks(ticks)
        axis.set_yticklabels([f'{t:g}'.replace('.', ',') for t in ticks])
        axis.grid(axis='y', color=GRID, lw=0.8)
        axis.tick_params(colors=MUTED, labelsize=8, length=0)
        axis.set_axisbelow(True)
        for side in ('top', 'right', 'left'):
            axis.spines[side].set_visible(False)
        axis.spines['bottom'].set_color(MUTED)
    axes[0].set_ylabel(ylabel, fontsize=9, color=MUTED)
    handles, labels = axes[0].get_legend_handles_labels()
    figure.legend(handles, labels, loc='upper center', bbox_to_anchor=(0.5, 0.925), ncol=4,
                  frameon=False, fontsize=8)
    figure.suptitle(title, fontsize=11, color=INK, y=0.985)
    figure.tight_layout(rect=(0, 0, 0.97, 0.88), w_pad=4)
    figure.savefig(RESULTS / name, facecolor='white')
    plt.close(figure)


plot('speedup', 'Ускорение S = T1 / Tp, K = 3, медиана пяти замеров', 'S', 8.6,
     [0, 2, 4, 6, 8], lambda t: t, 'speedup.png')
plot('efficiency', 'Эффективность E = S / p, K = 3, медиана пяти замеров', 'E', 1.1,
     [0, 0.2, 0.4, 0.6, 0.8, 1.0], lambda t: 1, 'efficiency.png')
