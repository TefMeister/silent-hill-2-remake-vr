"""hide.py 1|0: James's whole body hidden (1) or shown (0) through the connector, for dev pictures with the view turned
(devturn swings the view while the body stays: the jacket hangs in the picture)."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09d-b065-load-screen")); sys.path.insert(0, os.path.join(HERE, "..", "2026-12-09f-first-person"))
import pressrun as p
print(p.ue.call(p.ue.pawn(), "SetActorHiddenInGame", {"bNewHidden": sys.argv[1] == "1"}))
