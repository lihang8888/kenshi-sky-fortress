"""Reconstruct pre-deploy idle crew and first private path in the most recent session."""
import re, json, argparse
from pathlib import Path
from collections import defaultdict

COUNTERS = ('choices','goals','sources','found','stores','selected','walkChecks',
            'walkDenied','wallChecks','wallDenied','execution','executionDenied',
            'wallLocal','wallNoLayout','wallJobs','wallUnrelated','wallDisconnected','wallErrors',
            'wallNoFace','wallBadFeet','wallSplit','wallMixedLocal','wallSameFloor','wallOutside','wallMixedUnknown',
            'accepted','rejected')

def changes(start, end):
    # Older builds have no planner probes. Don't report missing data as zeros.
    if not start or 'choices' not in start or 'choices' not in end:
        return None
    diff = {k:int(end[k])-int(start[k]) for k in COUNTERS
            if start.get(k,'').isdigit() and end.get(k,'').isdigit()}
    return diff if 'choices' in diff and min(diff.values()) >= 0 else None

def trace(lines):
    reviews=defaultdict(list)
    baseline={}
    snapshots={}
    attached={}
    probes={}
    before={}
    events=[]
    open_event=None
    rebake=None
    for i,raw in enumerate(lines):
        tokens=raw.split(maxsplit=2)
        if len(tokens)<2:
            continue
        t,kind=tokens[:2]
        r=dict(re.findall(r'(\w+)=([^\s]+)',raw))
        who=r.get('character')
        if kind=='FloatingBaseMovementLab' and ' loaded' in raw:
            events.clear()
            probes.clear()
        if kind=='DECK_WORK_TRACE':
            probes=r
        if kind in ('FloatingBaseMovementLab','DECK_LOAD_ENTER','DECK_GROUP_END','VEHICLE_STAIR_RETRACT'):
            reviews.clear();before={};open_event=None
            baseline.clear();snapshots.clear();attached.clear()
            rebake=None
        if kind=='VEHICLE_DECK_NAVMESH_REBAKED':
            # Swapping the entire private mesh replaces every Context. Route
            # totals survive but WorkTrace starts over, even without ATTACHED.
            rebake=i
            reviews.clear()
            baseline.clear()
            before.clear()
        if kind=='DECK_CHARACTER_ATTACHED' and who:
            baseline.pop(who,None)
            reviews.pop(who,None)
            attached[who]=i
        if kind=='DECK_CREW_WORK' and who:
            # A crew member can become idle after successful paths. These
            # counters are cumulative and must not disqualify that sample.
            idle=all(r.get(k)=='1' for k in ('enabled','assigned','planning')) and all(r.get(k)=='0' for k in
                ('manual','moving','action','goal','protected','choosing'))
            if idle:
                reviews[who].append([t,r.get('phase'),r.get('decision')])
                baseline.setdefault(who,r)
            else:
                reviews.pop(who,None)
                baseline.pop(who,None)
        if kind=='VEHICLE_STAIR_WORK' and r.get('phase')=='before_deploy' and who:
            if r.get('private')=='1' and r.get('task')=='none' and r.get('moving')=='0' and reviews.get(who):
                snapshots[who]=(rebake,attached.get(who),r)
                before[who]={'samples':reviews[who].copy(),'firstPrivatePath':None,
                             'fromIdleSample':changes(baseline.get(who),r),'duringDeploy':None}
        if kind=='VEHICLE_STAIR_DEPLOY':
            open_event={'deploy':t,'open':None,'idle':before,'probes':probes.copy()}
            events.append(open_event)
            before={}
        if (open_event and kind=='VEHICLE_STAIR_WORK' and r.get('phase')=='before_release'
                and who in open_event['idle'] and r.get('private')=='1'):
            mesh,token,start=snapshots[who]
            if mesh==rebake and token==attached.get(who):
                open_event['idle'][who]['duringDeploy']=changes(start,r)
        if open_event and kind=='VEHICLE_STAIR_OPEN':
            open_event['open']=t
            open_event=None
        if open_event and kind=='DECK_CHARACTER_PATH' and r.get('accepted')=='1' and who in open_event['idle']:
            person=open_event['idle'][who]
            if person['firstPrivatePath'] is None:
                person['firstPrivatePath']={'time':t,'requests':r.get('requests'),'face':r.get('goalKey'),
                    'requestedY':r.get('requestedY'),'fixedWorld':r.get('fixedWorld')}
    return events

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    args=parser.parse_args()
    print(json.dumps(trace(args.log.read_text(encoding='utf-8-sig',errors='replace').splitlines()),indent=2))
