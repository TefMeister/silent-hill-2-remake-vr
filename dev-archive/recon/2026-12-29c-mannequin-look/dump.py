"""dump.py <type or 0xADDRESS> [words...] : a class's own fields and functions on a few lines (the engine's basic classes left out);
   with words only names holding one of them. An address = that object's class, and the VALUES of the fields shown. [SH2-149]"""
import sys, json, mq
SKIP = ("Actor", "Object", "Pawn", "Character", "Controller", "AIController", "ActorComponent", "SceneComponent", "PrimitiveComponent")
def typ(tn):
    for pre in ("", "BlueprintGeneratedClass ", "Class "):
        try: return mq.get("explorer/type", typeName=pre + tn)
        except Exception: pass
    return None
def dump(tn, words=(), obj=None, skip=SKIP):
    t = typ(tn)
    if not t: print("no such type:", tn); return
    ok = lambda n: not words or any(w.lower() in n.lower() for w in words)
    print("=====", t.get("fullName"), "| super", t.get("super"))
    f = [x for x in t.get("fields", []) if x.get("owner") not in skip and ok(x["name"])]
    m = ["%s(%s)%s" % (x["name"], ",".join(p["name"] for p in x.get("params", []) if not p["name"].startswith(("CallFunc_", "K2Node_", "Temp_", "L_"))), "->" + x["returnType"].replace("Property", "") if x.get("returnType") else "") for x in t.get("methods", []) if x.get("owner") not in skip and ok(x["name"]) and not x["name"].startswith("ExecuteUbergraph")]
    if obj:
        for x in f:
            v = mq.field(obj, x["name"]); s = json.dumps(v) if not isinstance(v, str) else v
            print("  %-38s %-10s <%s> = %s" % (x["name"], x.get("type", "").replace("Property", ""), x.get("owner"), s[:230]))
    else: print(" FIELDS:", "; ".join("%s:%s<%s>" % (x["name"], x.get("type", "").replace("Property", ""), x.get("owner")) for x in f))
    print(" METHODS:", "; ".join(m))
if __name__ == "__main__":
    a = sys.argv[1]
    if a.startswith("0x"):
        o = mq.get("explorer/object", address=a, depth=0); cls = o.get("classFullName") or o.get("className")
        print("object", a, o.get("fullName", "")[:200], "| class", cls)
        dump(cls, sys.argv[2:], a)
    else: dump(a, sys.argv[2:])
