"""hlslcheck.py <file.cpp> [...]: compile every built-in HLSL program of a source file (R"( ... )" blocks that hold
   a `ps(` or `void cs(` function) with the same compiler the plugin uses at run time, so a typo is found before a game launch.
   Exit 1 when one does not compile."""
import ctypes, re, sys

d3d = ctypes.WinDLL("d3dcompiler_47.dll")
d3d.D3DCompile.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_char_p,
                           ctypes.c_char_p, ctypes.c_uint, ctypes.c_uint, ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(ctypes.c_void_p)]
d3d.D3DCompile.restype = ctypes.c_long


def text_of(blob):
    vt = ctypes.cast(ctypes.cast(blob, ctypes.POINTER(ctypes.c_void_p))[0], ctypes.POINTER(ctypes.c_void_p))
    ptr = ctypes.WINFUNCTYPE(ctypes.c_void_p, ctypes.c_void_p)(vt[3])(blob)
    size = ctypes.WINFUNCTYPE(ctypes.c_size_t, ctypes.c_void_p)(vt[4])(blob)
    return ctypes.string_at(ptr, size).decode(errors="replace")


bad = 0
for path in sys.argv[1:]:
    src = open(path, encoding="utf-8").read()
    src = re.sub(r'\)"\s*R"\(', "", src)   # a program split into adjacent pieces of text (the compiler's 16 thousand character limit) is one program
    for n, body in enumerate(re.findall(r'R"\((.*?)\)"', src, re.S)):
        if "ps(" not in body and "void cs(" not in body: continue
        for entry, target in (("vs", "vs_5_0"), ("ps", "ps_5_0"), ("cs", "cs_5_0")):   # cs: 2026-12-22, wirepaint's compute program
            if " " + entry + "(" not in body: continue
            code, err = ctypes.c_void_p(), ctypes.c_void_p()
            b = body.encode()
            hr = d3d.D3DCompile(b, len(b), b"check", None, None, entry.encode(), target.encode(), 0, 0, ctypes.byref(code), ctypes.byref(err))
            if hr < 0:
                bad += 1
                print("%s, program %d, %s: DOES NOT COMPILE\n%s" % (path, n, entry, text_of(err) if err else "?"))
            else:
                print("%s, program %d, %s: compiles" % (path, n, entry))
sys.exit(1 if bad else 0)
