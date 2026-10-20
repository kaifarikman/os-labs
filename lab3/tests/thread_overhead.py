#!/usr/bin/env python3
"""Оценивает цену одного прохода без полезной работы: создание, ожидание и диагностика потоков."""
import csv
import re
import statistics
import subprocess
import sys

PASSES = 2000
writer = csv.writer(sys.stdout, lineterminator='\n')
writer.writerow(['threads', 'passes', 'median_seconds', 'microseconds_per_pass'])
for threads in (1, 2, 4, 8):
    data = f'{threads} 1\n' + '1\n' * threads
    times = []
    for _ in range(5):
        p = subprocess.run(['./lab3', '-t', str(threads), '-w', '1', '-k', str(PASSES)], input=data,
                           text=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=True,
                           timeout=120)
        times.append(float(re.search(r'elapsed_seconds=([0-9.]+)', p.stderr).group(1)))
    median = statistics.median(times)
    writer.writerow([threads, PASSES, f'{median:.6f}', f'{median / PASSES * 1e6:.1f}'])
