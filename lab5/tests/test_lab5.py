import math
import os
from pathlib import Path
import shutil
import struct
import subprocess as sp
import tempfile

ROOT = Path(__file__).resolve().parents[1]
checks = 0

def run(program, data, cwd=ROOT, ok=True, **kwargs):
    global checks
    p = sp.run([str(cwd / program)], input=data, cwd=cwd, capture_output=True, timeout=15, **kwargs)
    assert p.returncode == 0 if ok else p.returncode > 0, (program, data, p.returncode, p.stderr)
    assert b"Sanitizer" not in p.stderr and b"runtime error:" not in p.stderr, p.stderr
    checks += 1
    return p

def f32(x):
    return struct.unpack('f', struct.pack('f', x))[0]

def near(got, expected):
    assert math.isclose(float(got), f32(expected), rel_tol=3e-6, abs_tol=2e-7), (got, expected)

for version in (1, 2):
    for a in (0, .5, 1, -2):
        for h in (.1, .01, -.01):
            a, h = f32(a), f32(h)
            expected = ((math.cos(a+h)-math.cos(a))/h if version == 1 else
                        (math.cos(a+h)-math.cos(a-h))/(2*h))
            data = (('0\n' if version == 2 else '') + f'1 {a} {h}\n').encode()
            near(run('program2', data).stdout, expected)
            if version == 1:
                near(run('program1', data).stdout, expected)
            assert abs(expected + math.sin(a)) <= abs(h) + 1e-6
    for k in (1, 2, 10, 100, 10000):
        expected = (4*math.fsum((-1)**n/(2*n+1) for n in range(k)) if version == 1 else
                    2*math.prod(4*n*n/(4*n*n-1) for n in range(1,k+1)))
        data = (('0\n' if version == 2 else '') + f'2 {k}\n').encode()
        near(run('program2', data).stdout, expected)
        if version == 1: near(run('program1', data).stdout, expected)
        if k == 10000: assert abs(expected-math.pi) < .00011

for program, prefix, version in (('program1', '', 1), ('program2', '', 1),
                                  ('program2', '0\n', 2)):
    for token in ('1e-40', '-1e-40', '1e-45', '-1e-45', '0x1p-149'):
        tiny = f32(float.fromhex(token) if token.startswith('0x') else float(token))
        assert tiny != 0
        for a_text, h_text, a, h in ((token, '0.1', tiny, f32(.1)),
                                     ('1', token, 1.0, tiny)):
            expected = ((math.cos(a+h)-math.cos(a))/h if version == 1 else
                        (math.cos(a+h)-math.cos(a-h))/(2*h))
            near(run(program, (prefix + f'1 {a_text} {h_text}\n').encode()).stdout,
                 expected)

for program in ('program1', 'program2'):
    for data in (b'', b' \t\n', b'2 1', b'2 1\n'):
        run(program, data)
    for data in (b'3\n', b'1 0\n', b'1 0 0\n', b'1 inf 1\n', b'1 0 nan\n',
                 b'1 1e99 1\n', b'1 0 1e-99\n', b'1 1e-99 0.1\n',
                 b'1 -1e-99 0.1\n', b'1 0 -1e-99\n', b'1 0 1e99\n', b'1 0 -1e99\n', b'2 0\n', b'2 -1\n', b'2 1.5\n',
                 b'2 2147483648\n', b'2 9999999999999999999999\n', b'2 1 junk\n',
                 b'0 1\n', b'2 1\x00junk\n', b'2 '+'1'.encode()*10000):
        run(program, data, ok=False)
    for fd in (0, 1, 2):
        run(program, b'2 1\n', ok=False, preexec_fn=lambda fd=fd: os.close(fd))
    with open('/dev/full', 'wb') as full:
        p = sp.run([str(ROOT/program)], input=b'2 1\n', stdout=full, stderr=sp.PIPE,
                   cwd=ROOT, timeout=15)
        assert p.returncode > 0, (program, p.returncode, p.stderr)
        assert b'stdout:' in p.stderr and b'dlopen' not in p.stderr, p.stderr
        assert b'Sanitizer' not in p.stderr and b'runtime error:' not in p.stderr, p.stderr
        checks += 1
run('program1', b'0\n', ok=False)
p = run('program2', b'2 1\n0\n2 1\n0\n2 1\n')
for got, expected in zip(p.stdout.splitlines(), (4, 8/3, 4)): near(got, expected)
assert len(p.stdout.splitlines()) == 3
p = run('program2', b'0\n'*100 + b'2 1\n')
near(p.stdout, 4)

for target in (1, 2):
    for failure in ('missing', 'corrupt', 'Derivative', 'Pi'):
        with tempfile.TemporaryDirectory() as tmp:
            cwd = Path(tmp)
            for name in ('program1','program2','libimpl1.so','libimpl2.so'):
                shutil.copy2(ROOT/name, cwd/name)
            lib = cwd/f'libimpl{target}.so'
            lib.unlink()
            if failure == 'corrupt': lib.write_bytes(b'not ELF')
            elif failure not in ('missing', 'corrupt'):
                source = cwd/'stub.c'
                source.write_text('float Pi(int k) { return k; }' if failure == 'Derivative'
                                  else 'float Derivative(float a,float h) { return a+h; }')
                sp.run(['cc','-shared','-fPIC',str(source),'-o',str(lib)], check=True)
            run('program2', b'0\n' if target == 2 else b'', cwd, ok=False)
            if target == 1 and failure in ('missing','corrupt'):
                run('program1', b'2 1\n', cwd, ok=False)

for program in ('program1', 'program2'):
    elf = sp.check_output(['readelf','-d',str(ROOT/program)], text=True)
    assert ('libimpl1.so' in elf) == (program == 'program1')
    assert 'libimpl2.so' not in elf
print(f'PASS: {checks} process scenarios; numerical, switching, input, I/O, loader and ELF checks')
