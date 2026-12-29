"""guard_set.py : the one writer guard.py uses, for scripts that set James' health themselves. [SH2-149]"""
import json, urllib.request, mq
def setf(a, name, v):
    r = urllib.request.Request(mq.B + "explorer/field", data=json.dumps({"address": a, "fieldName": name, "value": v}).encode(), headers={"Content-Type": "application/json"})
    urllib.request.urlopen(r, timeout=4)
