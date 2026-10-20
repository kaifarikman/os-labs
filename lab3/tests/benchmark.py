#!/usr/bin/env python3
import csv
import random
import re
import statistics
import subprocess
import sys

sizes = [int(x) for x in sys.argv[1:]] or [256, 1024, 2048]
writer = csv.writer(sys.stdout, lineterminator='\n')
writer.writerow(['size', 'window', 'iterations', 'threads', 'run1', 'run2', 'run3', 'run4', 'run5', 'median', 'min', 'max', 'speedup', 'efficiency'])
for size in sizes:
    rng = random.Random(11)
    data = f'{size} {size}\n' + '\n'.join(' '.join(str(rng.randrange(1000)) for _ in range(size)) for _ in range(size)) + '\n'
    for window in (3, 7):
        base = None
        for threads in (1, 2, 4, 8):
            times = []
            for run in range(6):
                p = subprocess.run(['./lab3', '-t', str(threads), '-w', str(window), '-k', '3'], input=data, text=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=True, timeout=3600)
                elapsed = float(re.search(r'elapsed_seconds=([0-9.]+)', p.stderr).group(1))
                if run:
                    times.append(elapsed)
            median = statistics.median(times)
            if base is None:
                base = median
            speedup = base / median
            writer.writerow([size, window, 3, threads, *times, median, min(times), max(times), speedup, speedup / threads])
            sys.stdout.flush()
