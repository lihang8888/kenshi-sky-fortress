"""Reconstruct pre-deploy idle crew and first private path in the most recent session."""
import re, json, argparse
from pathlib import Path
from collections import defaultdict

def trace(lines):
    reviews=defaultdict(list)
    before={}
    events=[]
    open_event=None
    for raw in lines:
        tokens=raw.split(maxsplit=2)
        if len(tokens)<2:
            continue
        t,kind=tokens[:2]
        r=dict(re.findall(r'(\w+)=([^\s]+)',raw))
        who=r.get('character')
        if kind=='FloatingBaseMovementLab' and ' loaded' in raw:
            events.clear()
            reviews.clear();before={};open_event=None
        if kind in ('DECK_LOAD_ENTER','DECK_GROUP_END','VEHICLE_STAIR_RETRACT'):
            reviews.clear();before={};open_event=None
        if kind=='DECK_CREW_WORK' and who:
            idle=all(r.get(k)=='1' for k in ('enabled','assigned','planning')) and all(r.get(k)=='0' for k in
                ('manual','moving','action','goal','protected','choosing','accepted','rejected','searches'))
            if idle:
                reviews[who].append([t,r.get('phase'),r.get('decision')])
            else:
                reviews.pop(who,None)
        if kind=='VEHICLE_STAIR_WORK' and r.get('phase')=='before_deploy' and who:
            if r.get('private')=='1' and r.get('task')=='none' and r.get('moving')=='0' and reviews.get(who):
                before[who]={'samples':reviews[who].copy(),'firstPrivatePath':None}
        if kind=='VEHICLE_STAIR_DEPLOY':
            open_event={'deploy':t,'open':None,'idle':before}
            events.append(open_event)
            before={}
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
