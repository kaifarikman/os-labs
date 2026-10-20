#!/usr/bin/env python3
import pathlib
import subprocess
import tempfile
import time

results = pathlib.Path('results')
results.mkdir(exist_ok=True)
with tempfile.TemporaryFile(mode='w+') as source:
    size = 512
    source.write(f'{size} {size}\n')
    line = ' '.join(str(x % 1000) for x in range(size)) + '\n'
    source.write(line * size)
    source.seek(0)
    with open(results / 'threads.stderr', 'w') as err:
        proc = subprocess.Popen(['strace', '-f', '-e', 'trace=clone,clone3,futex', '-o', str(results / 'threads.trace'), './lab3', '-t', '4', '-w', '7', '-k', '3'], stdin=source, stdout=subprocess.DEVNULL, stderr=err)
        try:
            children = pathlib.Path(f'/proc/{proc.pid}/task/{proc.pid}/children')
            deadline = time.monotonic() + 10
            pid = None
            while time.monotonic() < deadline and proc.poll() is None:
                ids = children.read_text().split()
                if ids:
                    pid = ids[0]
                    break
                time.sleep(0.01)
            if not pid:
                raise RuntimeError('could not find traced process')
            captured = False
            while time.monotonic() < deadline and proc.poll() is None:
                ps = subprocess.run(['ps', '-T', '-p', pid, '-o', 'pid,tid,stat,comm'], text=True, capture_output=True)
                if ps.returncode == 0 and len(ps.stdout.splitlines()) >= 5:
                    (results / 'threads.ps.txt').write_text(ps.stdout)
                    captured = True
                    break
                time.sleep(0.01)
            if not captured:
                raise RuntimeError('did not observe four worker threads')
            if proc.wait(timeout=60):
                raise RuntimeError('traced program failed')
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait()
