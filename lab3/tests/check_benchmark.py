#!/usr/bin/env python3
import csv
from pathlib import Path
import statistics

rows = list(csv.DictReader((Path(__file__).resolve().parent.parent / 'results/benchmark.csv').open()))
expected = {(s, w, t) for s in (256, 1024, 2048) for w in (3, 7) for t in (1, 2, 4, 8)}
assert len(rows) == len(expected)
assert {(int(r['size']), int(r['window']), int(r['threads'])) for r in rows} == expected
for row in rows:
    assert int(row['iterations']) == 3
    times = [float(row[f'run{i}']) for i in range(1, 6)]
    assert min(times) > 0
    assert statistics.median(times) == float(row['median'])
    assert min(times) == float(row['min']) and max(times) == float(row['max'])
    base = next(float(r['median']) for r in rows if r['size'] == row['size']
                and r['window'] == row['window'] and r['threads'] == '1')
    speedup = base / float(row['median'])
    assert abs(float(row['speedup']) - speedup) < 1e-10
    assert abs(float(row['efficiency']) - speedup / int(row['threads'])) < 1e-10
print('24 configurations and calculated statistics verified')
