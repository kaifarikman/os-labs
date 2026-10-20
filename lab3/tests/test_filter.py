#!/usr/bin/env python3
import random
import subprocess

random.seed(11)
def reference(m, w, k):
    rows, cols = len(m), len(m[0]); radius = w // 2
    for _ in range(k):
        m = [[sorted(m[min(max(r+dy,0),rows-1)][min(max(c+dx,0),cols-1)]
                     for dy in range(-radius,radius+1) for dx in range(-radius,radius+1))[w*w//2]
              for c in range(cols)] for r in range(rows)]
    return m

count = 0
for rows, cols in [(1,1),(2,3),(5,4),(17,19)]:
    m = [[random.randrange(-100,101) for _ in range(cols)] for _ in range(rows)]
    data = f"{rows} {cols}\n" + "\n".join(" ".join(map(str,row)) for row in m) + "\n"
    for w in (1,3,5):
        for k in (0,1,2):
            expected = reference(m,w,k)
            for t in (1,2,8):
                p = subprocess.run(["./lab3","-t",str(t),"-w",str(w),"-k",str(k)], input=data, text=True, capture_output=True, timeout=10)
                assert p.returncode == 0, p.stderr
                got = [list(map(int,row.split())) for row in p.stdout.splitlines()]
                assert got == expected, (rows,cols,w,k,t,got,expected)
                count += 1
for args in (["-t","0","-w","3","-k","1"],["-t","1","-w","2","-k","1"]):
    assert subprocess.run(["./lab3",*args],input="1 1\n0\n",text=True,capture_output=True).returncode != 0
for bad in (" -1", "-1", " 1", "+1", "1x", "", "99999999999999999999"):
    for args in (["-t",bad,"-w","1","-k","1"],["-t","1","-w",bad,"-k","1"],["-t","1","-w","1","-k",bad]):
        p = subprocess.run(["./lab3",*args],input="1 1\n7\n",text=True,capture_output=True,timeout=5)
        assert p.returncode == 2, (args, p.returncode)
for data in ("0 1\n", "1 -1\n", "1 1\n2147483648\n", "1 1\n-2147483649\n",
             "1 2\n1\n", "1 1\nabc\n", "999999999999999999999 2\n",
             "1 1\n7\0junk\n", "1\0 1\n7\n", "1 1\n\0\n", "1 1\n" + "1" * 200 + "\n",
             "1 1\n4 extra\n", "1 1\n4 5\n", "1 1\n4\n\0"):
    p = subprocess.run(["./lab3", "-t", "2", "-w", "3", "-k", "1"],
                       input=data, text=True, capture_output=True, timeout=10)
    assert p.returncode != 0, data
for window in ("999999", "4294967295"):
    p = subprocess.run(["./lab3", "-t", "1", "-w", window, "-k", "1"],
                       input="1 1\n7\n", text=True, capture_output=True, timeout=10)
    assert p.returncode == 1 and "too large" in p.stderr, (window, p.returncode, p.stderr)
data = "2 2\n-2147483648 2147483647\n0 -1\n"
m = [[-2147483648, 2147483647], [0, -1]]
for t in (1, 8):
    p = subprocess.run(["./lab3", "-t", str(t), "-w", "7", "-k", "2"],
                       input=data, text=True, capture_output=True, timeout=10, check=True)
    assert [list(map(int, row.split())) for row in p.stdout.splitlines()] == reference(m, 7, 2)
print(f"lab3: {count} reference comparisons and invalid input checks passed")
