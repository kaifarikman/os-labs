import os
import select
import signal
import subprocess
from pathlib import Path

proc = subprocess.Popen(["./controller"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                        text=True, bufsize=1)
pids = []

def send(command):
    print(">", command if len(command) < 200 else "exec 30 [100000000 символов] z")
    proc.stdin.write(command + "\n")
    proc.stdin.flush()

def reply(expected=None):
    assert select.select([proc.stdout], [], [], 15)[0], "тайм-аут ответа"
    line = proc.stdout.readline().rstrip()
    print(line)
    if expected is not None:
        assert line == expected, (line, expected)
    return line

def run(command, expected):
    send(command)
    reply(expected)

def create(node, parent=-1):
    send(f"create {node} {parent}")
    status, pid = reply().split()
    assert status == "Ok:"
    pids.append(int(pid))
    return int(pid)

try:
    create(10)
    create(15, 10)
    middle = create(20, 10)
    create(30)
    run("create 10", "Error: Already exists")
    run("create 40 77", "Error: Parent not found")
    run("ping 77", "Error: Not found")
    run("ping 15", "Ok: 1")
    run("remove 20", "Ok")
    run("ping 15", "Ok: 1")
    middle = create(20, 10)
    run("exec 15\naaaaa\naaa", "Ok:15: 0;1;2")
    run("exec 15\nabracadabra\nmmm", "Ok:15: -1")
    os.kill(middle, signal.SIGSTOP)
    send("exec 15\nabracadabra\nabra")
    run("exec 30\nabc\nb", "Ok:30: 1")
    os.kill(middle, signal.SIGCONT)
    reply("Ok:15: 0;7")
    print(subprocess.check_output(["ps", "-o", "pid,ppid,stat,comm", "--ppid",
                                   str(proc.pid)], text=True))
    print("kill -9", middle)
    os.kill(middle, signal.SIGKILL)
    run("ping 20", "Ok: 0")
    run("ping 15", "Ok: 0")
    run("create 44 20", "Error: Parent is unavailable")
    run("exec 15\na\na", "Error:15: Node is unavailable")
    run("ping 10", "Ok: 1")
    run("exec 30\n" + "a" * 99999999 + "z\nz", "Ok:30: 99999999")
finally:
    proc.stdin.close()
    if proc.poll() is None:
        proc.terminate()
    proc.wait(timeout=5)
assert proc.returncode == 0
assert all(not Path(f"/proc/{pid}").exists() for pid in pids)
# Controller killed with SIGKILL: workers must exit and the socket directory must go.
proc = subprocess.Popen(["./controller"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
proc.stdin.write("create 1 -1\ncreate 2 1\n")
proc.stdin.flush()
workers = [int(proc.stdout.readline().split()[1]) for _ in range(2)]
proc.kill()
proc.wait()
proc.stdin.close()
proc.stdout.close()
import time
deadline = time.monotonic() + 3
def alive(pid):
    try:
        return Path(f"/proc/{pid}/stat").read_text().rsplit(")", 1)[1].split()[0] != "Z"
    except FileNotFoundError:
        return False
while time.monotonic() < deadline and any(alive(p) for p in workers):
    time.sleep(0.05)
assert not any(alive(p) for p in workers), "worker survived controller SIGKILL"
print("workers exited after controller SIGKILL")
print("OK")
