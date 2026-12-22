"""Combine consecutive captures of one build for a single play session and reload.
No game access or writes. Missing samples are left unknown. A prepared save is
only an expected count, never proof that Kenshi wrote or read individual objects.
"""
from pathlib import Path
import argparse
import json
import re
from report_ship_session import report


def number(row,key):
    value=row.get(key,'')
    return int(value) if value.isdigit() else None


def compare(expected,observed):
    return None if expected is None or observed is None else expected==observed


def journey(lines,version=None):
    runs=[]
    for line in lines:
        header=re.search(r'FloatingBaseMovementLab ([\d.]+) loaded',line)
        if header:
            runs.append((header[1],[]))
        if runs:
            runs[-1][1].append(line)
    if not runs:
        raise ValueError('No plugin session header')
    build=version or runs[-1][0]
    while runs and runs[-1][0]!=build:
        runs.pop()
    if not runs:
        raise ValueError('No session for '+build)
    start=len(runs)-1
    while start and runs[start-1][0]==build:
        start-=1
    prepared={}
    reloads=[]
    sessions=[]
    for _,run in runs[start:]:
        session=report(run)
        sessions.append(session)
        session['afterRetract']=[]
        session['passageEvents']=[]
        session['surfaceReviews']=[]
        session['mountsInPreview']=[]
        loading=closed=None
        for line in run:
            parts=line.split(maxsplit=2)
            if len(parts)<2:
                continue
            utc,event=parts[0],parts[1].rstrip(':')
            row=dict(re.findall(r'(\w+)=([^\s]+)',line))
            if event=='DECK_SAVE_PREPARED':
                m=re.search(r' slot=(.*?) present=[01]\b',line)
                if m:
                    prepared[m[1]]=dict(utc=utc,buildings=number(row,'buildings'),
                        passengers=number(row,'passengers')) if row.get('present')=='1' else None
            elif event=='DECK_SAVE_FAILED':
                prepared.clear()
            elif event=='DECK_LOAD_ENTER':
                closed=None
                slot=line.partition(' slot=')[2].strip()
                expected=prepared.get(slot)
                loading=dict(utc=utc,slot=slot,prepared=expected,complete=False,
                    bound=None,pending=None,passengers=None,buildingCountsMatch=None,
                    passengerCountsMatch=None,missing=[])
                reloads.append(loading)
            elif loading and event=='DECK_LOAD_BUILDINGS':
                loading.update(bound=number(row,'bound'),total=number(row,'total'),pending=number(row,'pending'))
            elif loading and event=='DECK_LOAD_BUILDING_MISSING':
                loading['missing'].append(row.get('uid'))
            elif loading and event=='DECK_LOAD_COMPLETE':
                loading.update(complete=True,passengers=number(row,'passengers'),
                    skipped=number(row,'skipped'),unloaded=number(row,'unloaded'),timedOut=number(row,'timedOut'))
                if loading['prepared']:
                    expected=loading['prepared']
                    loading['passengerCountsMatch']=compare(expected['passengers'],loading['passengers'])
                    counts=[compare(expected['buildings'],loading.get(k)) for k in ('bound','total')]
                    counts.append(compare(0,loading['pending']))
                    if None not in counts and expected['buildings'] is not None:
                        loading['buildingCountsMatch']=all(counts) and not loading['missing']
                loading=None
            elif event=='DECK_JOB_PASSAGE':
                # Motion, arrival and actual production are independent signals.
                # Keep identities and order across a transfer to world navigation.
                session['passageEvents'].append(dict(utc=utc,character=row.get('character'),
                    station=row.get('station'),event=row.get('event','unavailable'),
                    private=number(row,'local'),armed=number(row,'armed'),gap=row.get('gap'),
                    face=number(row,'face'),edge=number(row,'next')))
            elif event in ('DECK_WORK_NAV_REFRESH','DECK_WORK_NAV_RESULT'):
                session['surfaceReviews'].append(dict(utc=utc,event=event,
                    missing=number(row,'missing'),monitored=number(row,'monitored'),
                    newPaths=number(row,'newAccepted')))
            elif event=='VEHICLE_STAIR_RETRACT':
                closed=dict(utc=utc,workSamples=0,stockRises=0,risesWhileMoving=0,
                            reviews=0,loggedBatches=0,confirmedBatches=0,confirmedInMotion=0,
                            repeatedProduction=[])
                session['afterRetract'].append(closed)
            elif event in ('VEHICLE_STAIR_DEPLOY','VEHICLE_STAIR_OPEN','DECK_GROUP_END','DECK_GROUP_ACTIVATED'):
                closed=None
            elif closed and event=='DECK_CREW_WORK' and (row.get('pulse')=='urgent' or row.get('idleReview')=='1'):
                closed['reviews']+=1
            elif event=='DECK_WORK_CYCLE' and closed and 'building' in row:
                closed['workSamples']+=1
                if (number(row,'outputDelta') or 0)>0:
                    closed['stockRises']+=1
                    closed['risesWhileMoving']+=int(row.get('movingShip')=='1')
            elif event=='DECK_MOUNT_VISUAL' and row.get('preview')=='1':
                session['mountsInPreview'].append(dict(utc=utc,markers=number(row,'markers'),
                    skipped=number(row,'skipped'),updated=number(row,'updated'),
                    residual=row.get('maxLocalGapAfter') if number(row,'markers') else None))
        for window in session['factoryWindows']:
            if window['retractId'] is None:
                continue
            record=session['afterRetract'][window['retractId']-1]
            record['loggedBatches']+=window['batches']
            record['confirmedBatches']+=window['confirmedBatches']
            if window['moving']:
                record['confirmedInMotion']+=window['confirmedBatches']
            if window['confirmedBatches']>1 and window['firstConfirmedTick']!=window['lastConfirmedTick']:
                record['repeatedProduction'].append(window)
    return dict(build=build,reloads=reloads,sessions=sessions)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    parser.add_argument('--version')
    arg=parser.parse_args()
    files=[arg.log.with_suffix('.prev.txt'),arg.log]
    lines=[]
    for path in files:
        if path==arg.log or path.is_file():
            lines.extend(path.read_text(encoding='utf-8-sig',errors='replace').splitlines())
    print(json.dumps(journey(lines,arg.version),indent=2))
