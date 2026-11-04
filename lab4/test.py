#!/usr/bin/env python3
import os
from pathlib import Path
import signal
import subprocess
import time

here = Path(__file__).resolve().parent
lab2 = here.parent / 'lab2'
cases = [b'', b'\n\n', b'abc', 'Привет\tмир\n'.encode(),
         b'a' * 1023 + 'я мир\n'.encode(), b'a' * 1022 + '😀я\n'.encode(),
         ('слово test\t' * 30000 + '\n').encode()]
for data in cases:
    a = subprocess.run(['./lab2'], cwd=lab2, input=data, capture_output=True, timeout=30)
    b = subprocess.run(['./lab4'], cwd=here, input=data, capture_output=True, timeout=30)
    assert a.returncode == b.returncode == 0, (a.stderr, b.stderr)
    assert a.stdout == b.stdout
invalid_utf8 = (b'\xff', b'abc\xe2\x82', b'ab\xc3', b'\xf4\x90\x80\x80', b'\xf8\x88\x80\x80\x80',
                b'\xed\xa0\x80', b'\xc0\x80', b'\xe0\x80\x80', b'\xf0\x80\x80\x80')
for data in invalid_utf8:
    p = subprocess.run(['./lab4'], cwd=here, input=data, capture_output=True, timeout=10)
    assert p.returncode != 0, p.stderr
import tempfile
with tempfile.TemporaryDirectory() as directory:
    p = subprocess.run([str(here / 'lab4')], cwd=directory, input=b'data\n',
                       capture_output=True, timeout=10)
    assert p.returncode != 0 and b'exec worker' in p.stderr
for fd in (0, 1):
    p = subprocess.run([str(here / 'lab4')], cwd=here, stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
                       preexec_fn=lambda: os.close(fd), timeout=10)
    assert p.returncode != 0 and b'standard descriptor' in p.stderr
p = subprocess.Popen(['./lab4'], cwd=here, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                     preexec_fn=lambda: os.close(2), start_new_session=True)
try:
    out, _ = p.communicate(input=b'hello world\n', timeout=3)
    assert p.returncode != 0 and out == b''
finally:
    if p.poll() is None:
        os.killpg(p.pid, signal.SIGKILL)
        p.wait()

p = subprocess.Popen(['./lab4'], cwd=here, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                     stderr=subprocess.PIPE, start_new_session=True)
try:
    children_file = Path(f'/proc/{p.pid}/task/{p.pid}/children')
    deadline = time.monotonic() + 5
    ids = []
    while time.monotonic() < deadline:
        ids = [int(x) for x in children_file.read_text().split()]
        if len(ids) == 2: break
        time.sleep(.01)
    assert len(ids) == 2
    os.kill(ids[1], signal.SIGSTOP)
    p.stdin.close()
    p.stdin = None
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        stat = Path(f'/proc/{ids[0]}/stat')
        if not stat.exists() or stat.read_text().split()[2] == 'Z':
            break
        time.sleep(.01)
    else:
        raise AssertionError('first stage did not finish EOF')
    time.sleep(.2)
    assert p.poll() is None, 'parent rejected normal first-stage EOF'
    os.kill(ids[1], signal.SIGCONT)
    _, err = p.communicate(timeout=10)
    assert p.returncode == 0, err
finally:
    if p.poll() is None:
        os.killpg(p.pid, signal.SIGKILL)
        p.wait()
p = subprocess.Popen(['./lab4'], cwd=here, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                     stderr=subprocess.PIPE, start_new_session=True)
p.stdout.close()
try:
    _, err = p.communicate(input=b'data\n' * 10000, timeout=10)
    assert p.returncode != 0, err
finally:
    if p.poll() is None:
        os.killpg(p.pid, signal.SIGKILL)
        p.wait()
for stage in (0, 1):
    before = set(Path('/tmp').glob('os-lab4-*'))
    p = subprocess.Popen(['./lab4'], cwd=here, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, start_new_session=True)
    try:
        f = Path(f'/proc/{p.pid}/task/{p.pid}/children')
        deadline = time.monotonic() + 5
        ids = []
        while time.monotonic() < deadline:
            ids = [int(x) for x in f.read_text().split()]
            if len(ids) == 2: break
            time.sleep(.01)
        assert len(ids) == 2
        os.kill(ids[stage], signal.SIGSTOP)
        p.stdin.write(b'hello world\n')
        p.stdin.flush()
        time.sleep(.2)
        os.kill(ids[stage], signal.SIGKILL)
        p.wait(timeout=10)
        assert p.returncode != 0
        assert all(not Path(f'/proc/{pid}').exists() for pid in ids)
        assert set(Path('/tmp').glob('os-lab4-*')) == before
    finally:
        if p.poll() is None:
            os.killpg(p.pid, signal.SIGKILL)
            p.wait()
        for stream in (p.stdin, p.stdout, p.stderr): stream.close()

def worker_ids(parent):
    children = Path(f'/proc/{parent}/task/{parent}/children')
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        ids = [int(x) for x in children.read_text().split()]
        if len(ids) == 2:
            return ids
        time.sleep(.01)
    raise AssertionError('workers did not start')

def running(pid):
    stat = Path(f'/proc/{pid}/stat')
    try:
        return stat.read_text().rsplit(')', 1)[1].split()[0] != 'Z'
    except (FileNotFoundError, ProcessLookupError):
        return False

def wait_gone(ids):
    deadline = time.monotonic() + 3
    while time.monotonic() < deadline and any(running(pid) for pid in ids):
        time.sleep(.01)
    assert not any(running(pid) for pid in ids), 'worker remains'

for stage, name in ((0, b'upper'), (1, b'spaces')):
    p = subprocess.Popen(['./lab4'], cwd=here, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, start_new_session=True)
    try:
        ids = worker_ids(p.pid)
        os.kill(ids[stage], signal.SIGKILL)
        p.wait(timeout=5)
        err = p.stderr.read()
        assert p.returncode != 0
        assert b'worker terminated while waiting for input' in err, err
        assert b'worker %s (pid=%d) killed by signal 9' % (name, ids[stage]) in err, err
        wait_gone(ids)
    finally:
        if p.poll() is None:
            os.killpg(p.pid, signal.SIGKILL)
            p.wait()
        for stream in (p.stdin, p.stdout, p.stderr): stream.close()

p = subprocess.Popen(['./lab4'], cwd=here, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL,
                     stderr=subprocess.DEVNULL, start_new_session=True)
try:
    ids = worker_ids(p.pid)
    p.kill()
    p.wait(timeout=5)
    wait_gone(ids)
finally:
    p.stdin.close()
    try:
        os.killpg(p.pid, signal.SIGKILL)
    except ProcessLookupError:
        pass

p = subprocess.Popen(['./lab4'], cwd=here, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL,
                     stderr=subprocess.DEVNULL, start_new_session=True,
                     preexec_fn=lambda: signal.signal(signal.SIGTERM, signal.SIG_IGN))
try:
    ids = worker_ids(p.pid)
    os.kill(ids[0], signal.SIGKILL)
    assert p.wait(timeout=5) != 0
    wait_gone(ids)
finally:
    p.stdin.close()
    if p.poll() is None:
        os.killpg(p.pid, signal.SIGKILL)
        p.wait()
print(f'lab4: {len(cases)} comparisons, {len(invalid_utf8)} encoding errors, missing worker, closed output, 3 closed descriptors, delayed EOF, 2 worker failures, 2 idle worker deaths, parent death and ignored SIGTERM passed')
