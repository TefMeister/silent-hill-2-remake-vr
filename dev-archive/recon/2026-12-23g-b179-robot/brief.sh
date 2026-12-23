#!/usr/bin/env bash
# brief.sh: play.py's list without the lines that only repeat (the whole list stays in the run-NN log)
grep -vE "fire trigger \(lowered\): |ammo: (shot|filled)|shell ejected|hands' line against|hooks on|offset check|the pack is told that the shotgun|asked the game for its|swapped INTO|its mesh hangs" | cut -c1-${1:-215}
