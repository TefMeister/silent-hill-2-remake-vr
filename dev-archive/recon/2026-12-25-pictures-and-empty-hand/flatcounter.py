"""flatcounter.py [seconds] -- the game's own flat ammo read-out in its HUD (not our copy on the gun): how solid it is drawn, whether
its show / hide animation runs, the aim state; one line at every change (SH2-128, 2026-12-25). Do not run it with --help."""
import json, sys, time, urllib.parse, urllib.request
B = "http://127.0.0.1:8899/api/"


def get(p, **q): return json.load(urllib.request.urlopen(B + p + ("?" + urllib.parse.urlencode(q) if q else ""), timeout=8))


def call(a, n, args=None):
    r = urllib.request.Request(B + "explorer/method", data=json.dumps({"address": a, "methodName": n, "args": args or {}}).encode(), headers={"Content-Type": "application/json"})
    try: v = json.load(urllib.request.urlopen(r, timeout=6)).get("result")
    except Exception: return "ERR"
    return v.get("value", v) if isinstance(v, dict) and "value" in v else v


def field(a, n):
    v = get("explorer/field", address=a, fieldName=n).get("value"); return v.get("address") if isinstance(v, dict) and "address" in v else v


hud = [x for x in get("explorer/objects_by_class", className="/Script/SHProto.SHGameplayRangedWeaponDetailsWidget", limit=30)["results"] if "Default__" not in x["fullName"]]
hud = [x["address"] for x in hud if "GameplayHud_Widget_C.WidgetTree" not in x["fullName"] and "WidgetTree" in x["fullName"]][0]
box, show, hide = field(hud, "MainContainer"), field(hud, "ShowAnim"), field(hud, "HideAnim")
co = field(get("player")["pawn"]["address"], "Combat")
print("hides itself after", field(hud, "NotificationTime"), "s")
end, last = time.time() + (float(sys.argv[1]) if len(sys.argv) > 1 else 0.1), None
while time.time() < end:
    o = call(box, "GetRenderOpacity"); o = round(o, 1) if isinstance(o, float) else o
    now = o, call(hud, "IsAnimationPlaying", {"InAnimation": show}), call(hud, "IsAnimationPlaying", {"InAnimation": hide}), call(co, "GetCombatInputMode"), call(co, "IsInRangedAim") , call(co, "GetCombatPose")
    if now != last: last = now; print(time.strftime("%H:%M:%S"), "solid %s | show runs %s, hide runs %s | mode %s, aims %s, pose %s" % now, flush=True)
    time.sleep(0.1)
