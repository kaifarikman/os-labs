#!/usr/bin/env python3
import os
from pathlib import Path
import signal
import subprocess
import tempfile
import time

HERE = Path(__file__).resolve().parent
PROGRAM = HERE / "lab2"

cases = [
    (b"hello world\n", b"HELLO_WORLD\n"),
    ("привет\tмир\n\n".encode(), "ПРИВЕТ_МИР\n\n".encode()),
    (b"abc", b"ABC"),
    (b"", b""),
    (b"a " * 200000 + b"\n", b"A_" * 200000 + b"\n"),
]
for source, expected in cases:
    result = subprocess.run([PROGRAM], cwd=HERE, input=source, capture_output=True, timeout=20)
    assert result.returncode == 0, result.stderr
    assert result.stdout == expected, (len(result.stdout), len(expected))

bad = subprocess.run([PROGRAM], cwd=HERE, input=b"valid \xff\n", capture_output=True, timeout=10)
assert bad.returncode != 0, bad.stderr
invalid_utf8 = (b"ab\xc3", b"\xf4\x90\x80\x80", b"\xf8\x88\x80\x80\x80",
            b"\xed\xa0\x80", b"\xc0\x80", b"\xe0\x80\x80", b"\xf0\x80\x80\x80")
for source in invalid_utf8:
    result = subprocess.run([PROGRAM], cwd=HERE, input=source, capture_output=True, timeout=10)
    assert result.returncode != 0, source
with tempfile.TemporaryDirectory() as directory:
    missing = subprocess.run([PROGRAM], cwd=directory, input=b"hello\n", capture_output=True, timeout=10)
    assert missing.returncode != 0 and b"exec worker" in missing.stderr, missing.stderr

for fd in (0, 1):
    closed = subprocess.run([PROGRAM], cwd=HERE, stdin=subprocess.DEVNULL,
                            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
                            preexec_fn=lambda: os.close(fd), timeout=10)
    assert closed.returncode != 0 and b"standard descriptor" in closed.stderr, closed.stderr

proc = subprocess.Popen([PROGRAM], cwd=HERE, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                        stderr=subprocess.PIPE, start_new_session=True)
proc.stdout.close()
try:
    _, err = proc.communicate(input=b"hello world\n" * 10000, timeout=10)
    assert proc.returncode != 0, err
finally:
    if proc.poll() is None:
        os.killpg(proc.pid, signal.SIGKILL)
        proc.wait()

for stage in (0, 1):
    proc = subprocess.Popen([PROGRAM], cwd=HERE, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, start_new_session=True)
    try:
        children_file = Path(f"/proc/{proc.pid}/task/{proc.pid}/children")
        deadline = time.monotonic() + 5
        children = []
        while time.monotonic() < deadline:
            children = [int(x) for x in children_file.read_text().split()]
            if len(children) == 2:
                break
            time.sleep(0.01)
        assert len(children) == 2, children
        os.kill(children[stage], signal.SIGKILL)
        proc.wait(timeout=10)
        err = proc.stderr.read()
        assert proc.returncode != 0
        name = (b"upper", b"spaces")[stage]
        assert b"worker " + name + b" (pid=%d) killed by signal 9" % children[stage] in err, err
        assert b"pipeline closed its output before the input ended" in err, err
        for pid in children:
            assert not Path(f"/proc/{pid}").exists(), f"child {pid} remains"
    finally:
        if proc.poll() is None:
            os.killpg(proc.pid, signal.SIGKILL)
            proc.wait()
        for stream in (proc.stdin, proc.stdout, proc.stderr):
            if stream:
                stream.close()
print(f"lab2: {len(cases)} normal cases, {len(invalid_utf8)} invalid UTF-8 forms and 7 failure scenarios passed")
