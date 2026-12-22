"""bridge.py -- ask the MCP Game Bridge inside the running game (sh2vr b163 and later; row SH2-105), the way Enhanced
VR Presence's Game tab does: one question on the pipe \\\\.\\pipe\\mcp-game-bridge-<the game's process id>, then closed.

    python bridge.py list [prefix]        every value (or those whose name starts with prefix): name, rw|ro, value
    python bridge.py get <name>
    python bridge.py set <name> <value>   then prints the value read back
    python bridge.py raw <command ...>    any bridge command (info, ping, stats ...)

The pipe takes one program at a time: with the app's Game tab open a question can be refused for a moment; it is
tried again for two seconds. Read this header; do not run it with --help."""
import subprocess, sys, time

EXE = "SHProto-Win64-Shipping.exe"


def pid():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq " + EXE, "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    for line in out.splitlines():
        parts = [p.strip('"') for p in line.split('","')]
        if len(parts) > 1 and parts[0].lower() == EXE.lower():
            return int(parts[1])
    sys.exit("the game is not running")


def ask(command):
    path = r"\\.\pipe\mcp-game-bridge-%d" % pid()
    last = None
    for _ in range(40):
        try:
            with open(path, "r+b", buffering=0) as f:
                f.write(("1 " + command + "\n").encode("utf-8"))
                data = b""
                while True:
                    chunk = f.read(65536)
                    if not chunk:
                        break
                    data += chunk
                    lines = data.decode("utf-8", "replace").splitlines()
                    if lines and lines[-1].startswith("1 . ") and data.endswith(b"\n"):
                        return lines
        except OSError as e:
            last = e
            time.sleep(0.05)
    sys.exit("the bridge did not answer: %s" % last)


def values(prefix=""):
    out = []
    for line in ask("list"):
        if not line.startswith("1 + var "):
            continue
        head, _, help_ = line[8:].partition(" | ")
        name, kind, mode, value = (head.split(" ", 3) + [""])[:4]
        if name.startswith(prefix):
            out.append((name, kind, mode, value, help_))
    return out


def get(name):
    for n, _, _, value, _ in values(name):
        if n == name:
            return value
    sys.exit("no such value: " + name)


if __name__ == "__main__":
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    if a[0] == "list":
        for name, kind, mode, value, help_ in values(a[1] if len(a) > 1 else ""):
            print("%-30s %s %-10s %s" % (name, mode, value, help_))
    elif a[0] == "get":
        print(get(a[1]))
    elif a[0] == "set":
        answer = ask("set %s %s" % (a[1], a[2]))
        print(answer[-1][4:], "->", get(a[1]))
    elif a[0] == "raw":
        for line in ask(" ".join(a[1:])):
            print(line)
