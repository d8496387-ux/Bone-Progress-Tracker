#!/usr/bin/env python3
"""Read-only analyzer for Geometry Dash .gdlvl object records."""
from __future__ import annotations
import argparse, base64, collections, gzip, io, json, plistlib, sys
from pathlib import Path
MAX_OUTER=16*1024*1024
MAX_LEVEL=512*1024*1024
PRIORITY=(1,289,8,291)
TRIGGERS=(899,901,1006,1007,1049)
NAMES={1:"Black Gradient Square",8:"Black Gradient Spike",289:"Cornerless Grid Patterned Slope",291:"Cornerless Grid Patterned Wide Slope",899:"Color Trigger",901:"Move Trigger",1006:"Pulse Trigger",1007:"Alpha Trigger",1049:"Toggle Trigger"}
PROPS={4:"flip_x",5:"flip_y",6:"rotation",20:"editor_layer",21:"color_1_channel",22:"color_2_channel",23:"target_color",24:"z_layer",25:"z_order",32:"scale",35:"opacity",51:"target_group",57:"groups",121:"no_touch",128:"scale_x",129:"scale_y",134:"passable",135:"hide",155:"color_1_index",156:"color_2_index"}
class LevelError(ValueError): pass
def b64(v):
    raw=v.encode("ascii") if isinstance(v,str) else v
    raw=b"".join(raw.split())+b"="*(-len(raw)%4)
    try: return base64.b64decode(raw,altchars=b"-_",validate=True)
    except Exception as e: raise LevelError(f"Invalid base64url: {e}") from e
def gunzip(data,limit,label):
    try:
        with gzip.GzipFile(fileobj=io.BytesIO(data)) as z: out=z.read(limit+1)
    except (OSError,EOFError) as e: raise LevelError(f"Invalid {label} gzip: {e}") from e
    if len(out)>limit: raise LevelError(f"{label} exceeds safety limit")
    return out
def decode(data):
    try: outer=plistlib.loads(data.strip())
    except Exception: outer=plistlib.loads(gunzip(b64(data.strip()),MAX_OUTER,"outer plist"))
    if not isinstance(outer,dict) or not outer.get("k4"): raise LevelError("Missing plist k4 level data")
    inner=gunzip(b64(outer["k4"]),MAX_LEVEL,"inner level")
    try: return str(outer.get("k2","(unnamed level)")),inner.decode("utf-8")
    except UnicodeDecodeError as e: raise LevelError("Inner level is not UTF-8") from e
def parse_record(raw):
    a=raw.split(",")
    if len(a)<6 or len(a)%2: raise ValueError("incomplete key/value list")
    p={}
    for i in range(0,len(a),2):
        try: p[int(a[i])]=a[i+1]
        except ValueError as e: raise ValueError("invalid property key") from e
    if not {1,2,3}.issubset(p): raise ValueError("missing ID/X/Y")
    return p
def iter_records(level):
    first,sep,rest=level.partition(";")
    if not sep: raise LevelError("No semicolon-separated object records")
    try: parse_record(first); seq=(first+";"+rest).split(";")
    except ValueError: seq=rest.split(";")
    for r in seq:
        if r: yield r
def analyze(name,level):
    ids,exact,semantic,xy=(collections.Counter() for _ in range(4))
    per_exact,per_sem=collections.defaultdict(set),collections.defaultdict(set)
    pv=collections.defaultdict(lambda:collections.defaultdict(collections.Counter))
    groups=collections.Counter(); targets=collections.defaultdict(collections.Counter); color=collections.Counter()
    n=bad=runs=run_objs=max_run=run=0; previous=previous_id=None
    per_run=collections.Counter()
    for raw in iter_records(level):
        try: p=parse_record(raw); oid=int(p[1])
        except (ValueError,KeyError): bad+=1; continue
        n+=1; ids[oid]+=1; exact[raw]+=1; canon=tuple(sorted(p.items())); semantic[canon]+=1
        per_exact[oid].add(raw); per_sem[oid].add(canon); xy[(oid,p[2],p[3])]+=1
        if oid in PRIORITY:
            for k in PROPS:
                if k in p: pv[oid][k][p[k]]+=1
        if 57 in p:
            for g in filter(None,p[57].split(".")): groups[g]+=1
        if 51 in p:
            for g in filter(None,p[51].split(".")): targets[oid][g]+=1
        if oid==899 and 23 in p: color[p[23]]+=1
        if raw==previous: run+=1
        else:
            if run>1:
                runs+=1;run_objs+=run;max_run=max(max_run,run);per_run[previous_id]+=run
            previous,previous_id,run=raw,oid,1
    if run>1: runs+=1;run_objs+=run;max_run=max(max_run,run);per_run[previous_id]+=run
    xyid=collections.defaultdict(list); repeated=0
    for (oid,x,y),c in xy.items():
        xyid[oid].append(c)
        if c>1: repeated+=c
    priority=[]
    for oid in PRIORITY:
        props={}
        for k,c in sorted(pv[oid].items()):
            props[str(k)]={"name":PROPS[k],"values":dict(c.most_common(12)),"omitted":ids[oid]-sum(c.values())}
        priority.append({"id":oid,"name":NAMES.get(oid,str(oid)),"count":ids[oid],"share":round(ids[oid]*100/n,3) if n else 0,"unique_records":len(per_exact[oid]),"unique_xy":len(xyid[oid]),"max_same_xy":max(xyid[oid],default=0),"properties":props,"adjacent_duplicates":per_run[oid]})
    ranking=[{"id":oid,"name":NAMES.get(oid,"Unknown"),"count":c,"share":round(c*100/n,3) if n else 0,"unique_records":len(per_exact[oid]),"unique_xy":len(xyid[oid])} for oid,c in ids.most_common()]
    return {"level_name":name,"objects":n,"invalid_records":bad,"unique_ids":len(ids),"unique_xy":len({(x,y) for _,x,y in xy}),"unique_exact_records":len(exact),"exact_duplicates":n-len(exact),"exact_duplicate_percent":round((n-len(exact))*100/n,3) if n else 0,"unique_semantic_records":len(semantic),"semantic_duplicates":n-len(semantic),"objects_in_repeated_same_id_xy_groups":repeated,"unique_id_xy_tuples":len(xy),"consecutive_duplicate_runs":runs,"records_in_consecutive_duplicate_runs":run_objs,"max_consecutive_run":max_run,"ranking":ranking,"priority_ids":priority,"triggers":[{"id":i,"name":NAMES[i],"count":ids[i],"target_groups_key51":dict(targets[i])} for i in TRIGGERS],"trigger_targets_key51":{str(k):dict(v) for k,v in targets.items()},"color_trigger_targets_key23":dict(color),"group_memberships_key57":dict(groups),"group3_memberships":groups.get("3",0),"priority_group3_memberships":sum(pv[i][57].get("3",0) for i in PRIORITY),"trigger_target_group3_key51":sum(v.get("3",0) for v in targets.values()),"toggle_target_group7":targets[1049].get("7",0),"group7_memberships":groups.get("7",0),"scale_keys_absent_by_priority_id":{str(i):all(k not in pv[i] for k in (32,128,129)) for i in PRIORITY if ids[i]>0},"safety":{"read_only":True,"deduplication_applied":False,"safe_to_remove_duplicates":False}}
def markdown(r):
    o=[f"# Level analysis — {r['level_name']}","","## Summary","",f"- Objects: **{r['objects']:,}**; IDs: **{r['unique_ids']}**; unique X/Y: **{r['unique_xy']:,}**",f"- Exact duplicate records: **{r['exact_duplicates']:,} ({r['exact_duplicate_percent']}%)**",f"- Objects in repeated same-ID/X/Y groups: **{r['objects_in_repeated_same_id_xy_groups']:,}**",f"- Adjacent identical runs: **{r['consecutive_duplicate_runs']:,}**, {r['records_in_consecutive_duplicate_runs']:,} records; max {r['max_consecutive_run']}","","## ID ranking","","| ID | Name | Count | Share | Unique records | Unique X/Y |","|---:|---|---:|---:|---:|---:|"]
    for x in r["ranking"][:20]: o.append(f"| {x['id']} | {x['name']} | {x['count']:,} | {x['share']}% | {x['unique_records']:,} | {x['unique_xy']:,} |")
    o+=["","## Priority IDs",""]
    for x in r["priority_ids"]:
        o += [f"### {x['id']} — {x['name']}",f"{x['count']:,} instances; {x['unique_records']:,} serialized variants; {x['unique_xy']:,} coordinates; max {x['max_same_xy']} at one ID/X/Y.","","| Property | Values | Omitted |","|---|---|---:|"]
        for p in x["properties"].values(): o.append(f"| {p['name']} | {', '.join(f'{v} × {n:,}' for v,n in p['values'].items()) or '(none)'} | {p['omitted']:,} |")
        o.append("")
    o+=["## Triggers/groups","","| ID | Trigger | Count | Targets (key 51) |","|---:|---|---:|---|"]
    for x in r["triggers"]: o.append(f"| {x['id']} | {x['name']} | {x['count']} | {', '.join(f'{g} × {n}' for g,n in x['target_groups_key51'].items()) or 'not serialized'} |")
    o += ["",f"Group 3 memberships: {r['group3_memberships']:,}; priority IDs: {r['priority_group3_memberships']:,}.",f"Explicit key-51 trigger targets to group 3: {r['trigger_target_group3_key51']:,}.",f"Toggle target group 7: {r['toggle_target_group7']}; group 7 memberships: {r['group7_memberships']}.",f"Color Trigger target key 23: {json.dumps(r['color_trigger_targets_key23'],sort_keys=True)}.","Scale-field absence by ID is reported in JSON as scale_keys_absent_by_priority_id.","","## Decision","","Read-only report; no GameObjects are deleted, merged or suppressed. Record equality does not prove render or gameplay equivalence.", "Draw-call work must be measured by native batch (atlas/texture, blend, Z and visit order), not object ID. Reusable geometry must preserve per-instance transform, UV, color, alpha, Z and collision identity.", "Do not modify atlas uploads or CCSpriteBatchNode::draw while the beta.2 Android crash-containment retest is unresolved.",""]
    return "\n".join(o)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("level",type=Path);p.add_argument("--format",choices=("markdown","json"),default="markdown");p.add_argument("--output",type=Path);a=p.parse_args()
    try: name,data=decode(a.level.read_bytes());r=analyze(name,data)
    except (OSError,LevelError) as e: print(f"error: {e}",file=sys.stderr);return 2
    output=json.dumps(r,ensure_ascii=False,indent=2) if a.format=="json" else markdown(r)
    if a.output:a.output.write_text(output+"\n",encoding="utf-8")
    else:print(output)
    return 0
if __name__=="__main__": raise SystemExit(main())
