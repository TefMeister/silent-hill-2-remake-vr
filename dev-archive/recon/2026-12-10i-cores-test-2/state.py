"""state.py: paused? the pad box? James's place and the last alive / health lines. Changes nothing."""
import os, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(H)
for d in ("2026-12-09d-b065-load-screen", "2026-12-09f-first-person", "2026-12-10d-less-to-draw"): sys.path.insert(0, os.path.join(R, d))
import pressrun as p, unpause, measure as m
print("paused:", unpause.paused(), "| menus:", len(list(unpause.menu())), "| pad box:", m.box_up(), "| James at", p.ue.loc(p.ue.pawn()))
t = p.log_from(max(0, p.log_len() - 300000)).splitlines()
for k in ("alive:", "watch: health", "watch: the menu", "paused", "Pause"):
    x = [l[:210] for l in t if k in l]; print(k, len(x), x[-2:])
p.vb_sim.screenshot(os.path.join(H, "state-now.png"))
