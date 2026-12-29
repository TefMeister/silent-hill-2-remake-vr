"""inter.py : what James's interaction part sees now, and each near pickup's icon state, detectable and distance. [SH2-149 step 6]"""
import mq, json
j=mq.james(); at=mq.loc(j)
t=mq.get("explorer/type",typeName=mq.get("explorer/object",address=j,depth=0).get("classFullName") or "Class /Script/SHProto.SHCharacterPlay")
parts=[x["name"] for x in t["fields"] if "nteract" in x["name"] or "etect" in x["name"]]; 
for n in parts:
    v=mq.field(j,n); print("James.",n,str(v)[:160])
    if isinstance(v,dict) and v.get("address"):
        c=v.get("className")
        try: ct=mq.get("explorer/type",typeName="Class /Script/SHProto."+c)
        except Exception as e: print(e); continue
        for x in ct["fields"]:
            if x["owner"] not in("ActorComponent","Object","SceneComponent"): print("     ",x["name"],str(mq.field(v["address"],x["name"]))[:190])
for i in mq.of("/Script/SHProto.SHItemBase"):
    p=mq.loc(i["address"])
    if not isinstance(p,dict) or mq.dist(p,at)>400: continue
    ic=mq.field(i["address"],"InteractionIcon")["address"]; print(round(mq.dist(p,at)),"cm",(mq.field(i["address"],"ItemData") or {}).get("RowName"),"icon state",mq.field(ic,"State"),"disabled",mq.call(i["address"],"IsItemDisabled"))
