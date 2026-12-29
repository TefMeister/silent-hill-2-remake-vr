"""crash_top.py [minutes, 10]: the newest crash report of the game if it is younger than that: its message and its first six
addresses, or "no crash report". The report's text is read from the game's own Saved/Crashes. [ID SH2-142, SH2-145]"""
import glob, os, re, sys, time
C = os.path.join(os.environ["LOCALAPPDATA"], "SilentHill2", "Saved", "Crashes")
d = max(glob.glob(os.path.join(C, "*")), key=os.path.getmtime, default=None)
if not d or time.time() - os.path.getmtime(d) > 60 * float(sys.argv[1] if len(sys.argv) > 1 else 10): print("   no crash report"); sys.exit()
s = open(os.path.join(d, "CrashContext.runtime-xml"), encoding="utf-8", errors="replace").read()
g = lambda t: (re.search("<%s>(.*?)</%s>" % (t, t), s, re.S) or [None, "?"])[1].strip()
print("   CRASH REPORT %s: %s | %s s after the start" % (time.strftime("%H:%M:%S", time.localtime(os.path.getmtime(d))), g("ErrorMessage")[:140], g("SecondsSinceStart")))
print("   " + " <- ".join(re.findall(r"\+ ([0-9a-fA-F]+)", g("PCallStack"))[:6]))
