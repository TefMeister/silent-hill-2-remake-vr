#!/usr/bin/env bash
# vis.sh <word>: are the pieces of each gun of ours switched on? (parts.py, one short line per gun)
python "$(dirname "$0")/../2026-12-23-new-weapons-part-4/parts.py" | grep -E "Shotgun|Pistol" | sed -E 's/; first at.*//; s/WeaponShotgun_Alt_D_BP_C_[0-9]+/sawn-off or shotgun/; s/_BP_C_21474/ 21474/' | tr '\n' '|' | sed "s/^/[$1] /"; echo
