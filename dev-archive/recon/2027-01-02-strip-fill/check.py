"""check.py : the strip fill's two stand-in spots and its two stubs, checked with no game running (SH2-082, b271).
1. In the game's program file: the bytes before each call are the ones stripfill.cpp asks for, each call goes where the settings say,
   and what the code around reads from the frame is what settings_stripfill.h names.
2. The two stubs' bytes (copied from stripfill.cpp) disassembled: the game's call first, our call second, the answer handed back.
Run: python check.py   (needs recon/2026-12-31-bounce-light/pe.py)"""
import os, re, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "2026-12-31-bounce-light"))
import capstone
import pe

BASE = 0x140000000
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "..", "native", "src")
settings = open(os.path.join(SRC, "settings_stripfill.h"), encoding="utf-8").read()
cpp = open(os.path.join(SRC, "stripfill.cpp"), encoding="utf-8").read()
ok = True


def num(name):
    return int(re.search(r"%s = (0x[0-9A-Fa-f]+)" % name, settings).group(1), 16)


def arr(text, name):
    body = re.search(r"%s\[\d+\] = \{(.*?)\};" % name, text, re.S).group(1)
    body = re.sub(r"//[^\n]*", "", body)
    return bytes(int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{2}", body))


def say(good, what):
    global ok
    ok = ok and good
    print(("ok    " if good else "WRONG ") + what)


for site in ("FOG", "GRID"):
    call = BASE + num("STRIPFILL_%s_CALL_RVA" % site)
    target = BASE + num("STRIPFILL_%s_TARGET_RVA" % site)
    before = arr(settings, "STRIPFILL_%s_BEFORE" % site)
    got = pe.read(call - len(before), len(before) + 5)
    say(got[:len(before)] == before and got[len(before)] == 0xE8, "%s: the %d bytes before the call at %x and its E8" % (site, len(before), call))
    rel = struct.unpack("<i", got[len(before) + 1:])[0]
    say(call + 5 + rel == target, "%s: the call goes to %x" % (site, target))

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
for name, want in (("FOG", ["sub rsp, 0x28", "call qword ptr [rip + 0x26]", "mov qword ptr [rsp + 0x20], rax", "mov rcx, r12", "mov rdx, rbp",
                            "call qword ptr [rip + 0x1d]", "mov rax, qword ptr [rsp + 0x20]", "add rsp, 0x28", "ret"]),
                   ("GRID", ["sub rsp, 0x28", "call qword ptr [rip + 0x26]", "mov qword ptr [rsp + 0x20], rax", "mov rcx, r15", "mov rdx, rbp", "mov r8, r14",
                             "call qword ptr [rip + 0x1a]", "mov rax, qword ptr [rsp + 0x20]", "add rsp, 0x28", "ret"])):
    code = arr(cpp, "static const uint8_t " + name)
    lines, slots = [], []
    for i in md.disasm(code, 0):
        lines.append("%s %s" % (i.mnemonic, i.op_str) if i.op_str else i.mnemonic)
        if i.mnemonic == "call":
            slots.append(i.address + i.size + int(i.op_str.split("+")[1].strip(" ]"), 16))
    say(lines == want, "%s stub reads: %s" % (name, " ; ".join(lines)))
    say(slots == [0x30, 0x38] and len(code) <= 0x30, "%s stub: its two calls read their addresses at stub + 0x30 and + 0x38, the code ends before them (%d bytes)" % (name, len(code)))

# what the code around the spots does with the frame (the lines are the proof the settings' offsets quote)
def has(va, n, text):
    code = pe.read(va, n)
    return any(text in ("%s %s" % (i.mnemonic, i.op_str)) for i in md.disasm(code, va))

say(has(0x143971A72, 8, "mov qword ptr [rbp + 0x710], rsi"), "fog: the light picture is kept at [rbp + 0x710] right after its making")
say(has(0x143970B49, 4, "mov qword ptr [rbp + 0x58], r13"), "fog: the eye's view is kept at [rbp + 0x58]")
say(has(0x1439726C9, 5, "mov r12, qword ptr [rsp + 0x68]"), "fog: r12 is loaded with the builder ([rsp + 0x68] = [rbp - 0x98]) before our spot")
say(has(0x1439709D6, 8, "lea rbp, [rsp - 0x1030]") and has(0x1439709DE, 5, "mov eax, 0x1130"), "fog: rbp = rsp + 0x100 inside the function (so [rsp + 0x68] is [rbp - 0x98])")
say(has(0x14358B0BB, 5, "mov qword ptr [rsp + 0x68], rax"), "grid: the first time-blended picture is kept at [rsp + 0x68]")
say(has(0x14358B0EA, 5, "mov qword ptr [rsp + 0x60], rax"), "grid: the second at [rsp + 0x60]")
say(has(0x143589F7E, 7, "lea rbp, [r11 - 0xdd8]") and has(0x143589F85, 7, "sub rsp, 0xea0"), "grid: rbp = rsp + 0x100 inside the function (seven pushes, then 0xEA0)")
say(has(0x143589FAF, 3, "mov r14, r8") and has(0x143589FB9, 3, "mov r15, rdx"), "grid: r15 = the builder (second argument), r14 = the view (third)")
print("ALL AS FOUND" if ok else "SOMETHING IS NOT AS THE CODE EXPECTS")
sys.exit(0 if ok else 1)
