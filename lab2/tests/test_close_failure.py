#!/usr/bin/env python3
import os
from pathlib import Path
import subprocess
import tempfile

here = Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory() as directory:
    executable = Path(directory) / 'lab2-close-failure'
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Wpedantic',
                    str(here / 'src/main.c'), str(here / 'tests/fail_close.c'),
                    '-Wl,--wrap=close', '-o', str(executable)], check=True)
    for child, fd in ((False, 3), (False, 4), (False, 7), (True, 3)):
        env = dict(os.environ, CLOSE_FAIL_FD=str(fd), CLOSE_FAIL_CHILD=str(int(child)))
        result = subprocess.run([executable], cwd=here, input=b'hello world\n',
                                capture_output=True, env=env, timeout=10)
        assert result.returncode != 0, (child, fd, result.stdout, result.stderr)
        assert b'close pipe' in result.stderr, result.stderr
print('lab2: four close failure scenarios passed')
