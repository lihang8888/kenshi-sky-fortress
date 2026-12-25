"""Read-only, one report per plugin session. Absence of a sample is not a pass."""
from collections import Counter, defaultdict
from pathlib import Path
from datetime import datetime
import argparse
import json
import re


def produced_since(boundary, row):
    # Timestamps are truncated to seconds. Count only deposits whose delay
    # cannot put their actual production on the other side of the boundary.
    if not boundary or not row.get('age','').isdigit():
        return False
    try:
        start = datetime.strptime(boundary, '%Y-%m-%dT%H:%M:%SZ')
        recorded = datetime.strptime(row['utc'], '%Y-%m-%dT%H:%M:%SZ')
    except ValueError:
        return False
    return 0 <= int(row['age']) < ((recorded-start).total_seconds()-1)*1000


class WorkPeriods:
    """Separate no-gangway production from observations made during a handoff."""

    @staticmethod
    def choices(row):
        keys=['sources','found','stores','available','groundSources','groundOutside',
              'looseQueries','looseDirect','looseItems']
        for group in (('facilityLocal','facilityWorld'),('planGoal','planNoQuery','planNoMatch','planMatchNoGoal'),
                      ('planReads','planReused','shipLocal','shipWorld'),('targetLocal','targetWorld'),
                      ('deliveryLocal','deliveryWorld'),('scoreLocal','scoreWorld'),('conditionLocal','conditionWorld'),
                      ('actionLocal','actionWorld'),('beginOK','beginFailed'),('checkOK','checkFailed'),('nextReady','nextWait'),
                      ('haulLocal','haulWorld'),('wallLocal','wallWorld'),('walkOK','walkFailed'),
                      ('routeOK','routeHere','routeThere','routeWall','routeOther','routeUnknown')):
            if all(row.get(k,'').isdigit() for k in group):
                keys.extend(group)
        return {k:int(row[k]) for k in keys
                if row.get(k,'').isdigit()}

    @staticmethod
    def assignments(row):
        raw=row.get('assignments','')
        count=row.get('perma',row.get('permanent',''))
        if not count.isdigit():
            return None
        if raw=='none' and int(count)==0:
            return []
        fields=raw.split(',')
        if not 0<len(fields)<=32 or len(fields)!=int(count):
            return None
        result=[]
        for value in fields:
            parts=value.split(':')
            if (len(parts)!=7 or parts[-1] not in ('Y','N','?') or
                    not all(v.isdigit() for v in parts[1:6]) or
                    not (parts[0]=='?' or parts[0].isdigit())):
                return None
            result.append(dict(job=int(parts[0]) if parts[0]!='?' else None,
                               target=list(map(int,parts[1:6])),
                               inCatalog={'Y':True,'N':False,'?':None}[parts[-1]]))
        return result

    def __init__(self):
        self.periods = []
        self.handoffs = []
        self.open_period = self.handoff = None
        self.before, self.idle, self.sampled = {}, {}, set()
        self.deployed = False
        self.factory_ready = None

    def observe(self, event, row):
        utc, who = row['utc'], row.get('character')
        if event == 'DECK_FACTORY' and row.get('ready') in ('0','1'):
            self.factory_ready = row['ready'] == '1'
        if event in ('DECK_LOAD_ENTER', 'DECK_GROUP_END', 'DECK_GROUP_ACTIVATED',
                     'VEHICLE_STAIR_DEPLOY', 'VEHICLE_STAIR_OPEN', 'VEHICLE_STAIR_RETRACT'):
            if self.open_period:
                self.open_period.update(endUTC=utc, endEvent=event)
            self.open_period = None
            if event == 'DECK_LOAD_ENTER':
                self.deployed = False
            if event in ('DECK_LOAD_ENTER', 'DECK_GROUP_END', 'DECK_GROUP_ACTIVATED'):
                self.handoff = None
            if event == 'VEHICLE_STAIR_DEPLOY':
                self.handoff = dict(deployUTC=utc, openUTC=None, retractUTC=None, idleCrew=self.before)
                self.handoffs.append(self.handoff)
                self.deployed = True
            if event == 'VEHICLE_STAIR_OPEN':
                self.deployed = True
                if self.handoff:
                    self.handoff['openUTC'] = utc
            if event == 'VEHICLE_STAIR_RETRACT':
                self.deployed = True
                if self.handoff:
                    self.handoff['retractUTC'] = utc
            if event == 'VEHICLE_STAIR_RETRACT' or (event == 'DECK_GROUP_ACTIVATED' and row.get('liveShiftVerified') == '1'):
                phase = 'afterRetract' if event == 'VEHICLE_STAIR_RETRACT' else (
                    'reactivated' if self.deployed else 'beforeFirstDeploy')
                self.open_period = dict(phase=phase, startUTC=utc, endUTC=None, endEvent=None,
                                        factoryHookReady=self.factory_ready,
                                        reviews=0, loggedBatches=0, confirmedBatches=0, confirmedInMotion=0,
                                        dropped=0, repeated=[])
                self.periods.append(self.open_period)
            self.before, self.idle, self.sampled = {}, {}, set()
            return
        if self.open_period and event == 'DECK_FACTORY_DROPPED' and row.get('count','').isdigit():
            self.open_period['dropped'] += int(row['count'])
        if not who:
            return
        if event == 'DECK_CREW_WORK':
            if self.open_period and (row.get('pulse') == 'urgent' or row.get('idleReview') == '1'):
                self.open_period['reviews'] += 1
            if (row.get('enabled') == row.get('assigned') == row.get('planning') == '1' and
                    all(row.get(k) == '0' for k in ('manual','moving','action','choosing','goal','protected'))):
                self.idle.setdefault(who,utc)
            else:
                self.idle.pop(who,None)
        if (event == 'DECK_CHARACTER_END' or (event == 'DECK_CHARACTER_PATH' and row.get('accepted') == '1')
                or (event == 'DECK_WORK_CYCLE' and row.get('state') != 'idle')):
            self.idle.pop(who,None)
            self.before.pop(who,None)
        if event == 'VEHICLE_STAIR_WORK' and row.get('phase') == 'before_deploy':
            if who in self.sampled:
                self.before, self.sampled = {}, set()
            self.sampled.add(who)
            if (row.get('task') == 'none' and row.get('moving') == '0' and
                    any(row.get(k,'').isdigit() and int(row[k]) for k in ('jobs','perma'))):
                self.before[who] = dict(sampleUTC=utc, planningSeenUTC=self.idle.get(who),
                                        permanent=int(row['perma']) if row.get('perma','').isdigit() else None,
                                        assignments=self.assignments(row),
                                        beforeChoices=self.choices(row), firstAcceptedPath=None, globalTask=None,
                                        privateTask=None, followup=None, firstIdleAfterRetract=None)
        if not self.handoff or who not in self.handoff['idleCrew']:
            return
        record = self.handoff['idleCrew'][who]
        if (event == 'DECK_CHARACTER_PATH' and row.get('accepted') == '1' and
                not self.handoff['retractUTC'] and not record['firstAcceptedPath']):
            prior = record['beforeChoices']
            current = self.choices(row)
            delta = {k:v-prior[k] for k,v in current.items() if k in prior and v >= prior[k]}
            record['firstAcceptedPath'] = dict(utc=utc, face=row.get('goalKey'), requestedY=row.get('requestedY'),
                                               beforeOpenEvent=self.handoff['openUTC'] is None,
                                               choicesSinceDeploy=delta)
        if self.handoff['retractUTC'] and not record['firstIdleAfterRetract'] and (
                (event == 'DECK_WORK_CYCLE' and row.get('state') == 'idle') or
                (event == 'VEHICLE_STAIR_WORK' and row.get('phase') in ('followup1','followup2','before_deploy')
                 and row.get('task') == 'none' and row.get('moving') == '0')):
            record['firstIdleAfterRetract'] = dict(utc=utc, event=event)
        if event == 'VEHICLE_STAIR_WORK':
            field = {'global':'globalTask', 'private':'privateTask', 'followup1':'followup'}.get(row.get('phase'))
            if field and not record[field] and bool(self.handoff['retractUTC']) == (field == 'followup'):
                record[field] = dict(utc=utc, task=row.get('task'), subject=row.get('subject'), moving=row.get('moving'),
                                     assignments=self.assignments(row), choices=self.choices(row))

    def deposit(self, row, output):
        period = self.open_period
        if not period:
            return
        period['loggedBatches'] += 1
        if not produced_since(period['startUTC'],row):
            return
        period['confirmedBatches'] += 1
        period['confirmedInMotion'] += int(output['moving'])
        tick = int(row['tick'])
        first = output.setdefault('periodFirstTick',tick)
        if first != tick and 'periodSecondTick' not in output:
            output['periodSecondTick'] = tick
            period['repeated'].append(dict(window=output['window'], zone=output['zone'],
                building=output['building'], moving=output['moving'], farm=output['farm'],
                firstTick=first, secondTick=tick))


def report(lines, version=None):
    sessions = []
    for line in lines:
        match = re.search(r'FloatingBaseMovementLab ([\d.]+) loaded', line)
        if match:
            sessions.append((match[1], []))
        if sessions:
            sessions[-1][1].append(line)
    found = [s for s in sessions if not version or version == s[0]]
    if not found:
        raise ValueError('Requested session not found. Check the rotated movement-check.prev.txt.')
    build, session = found[-1]
    events = defaultdict(list)
    alerts, phases = [], []
    after_retract = False
    retract_utc, retract_id = None, 0
    attempts, pending = [], {}
    work_periods = WorkPeriods()
    output_windows = {}
    string_samples = []
    combat = []
    supplier_intervals, current_worker = [], {}
    boundaries = 0
    for raw in session:
        parts = raw.split(maxsplit=2)
        if len(parts) < 2:
            continue
        time, event = parts[0], parts[1].rstrip(':')
        row = dict(re.findall(r'(\w+)=([^\s]+)',raw))
        row['utc'] = time
        if event in ('FREE_FLIGHT_MEMBER_REJECT','FREE_FLIGHT_STEP_FAILED'):
            reason = re.search(r'reason="([^"]+)', raw)
            if reason:
                row['reason'] = reason[1].split(' phase=', 1)[0]
        if event.startswith('DECK_COMBAT_'):
            # Ogre inserts spaces in Vector3. Preserve the complete vectors
            # and log order even for several shots within one clock second.
            row.update(re.findall(r'(\w+)=(Vector3\([^)]*\))',raw))
            combat.append(dict(row,event=event[len('DECK_COMBAT_'):]))
        if event in ('DECK_LOCAL_COST','VEHICLE_STAIR_DEPLOY','VEHICLE_STAIR_INTERIOR_REBAKE','VEHICLE_STAIR_OPEN'):
            counters=('nxuCalls','nxuWaits','nxuClears')
            if all(row.get(key,'').isdigit() for key in counters):
                string_samples.append(dict(utc=time,event=event,**{key:int(row[key]) for key in counters}))
        events[event].append(row)
        work_periods.observe(event,row)
        who = row.get('character')
        # These counters are cumulative per private character lifetime.
        # A log may end while the crew is still working, so report only
        # the last complete sample, never extrapolate an unobserved tail.
        if event in ('DECK_LOAD_ENTER','DECK_GROUP_ACTIVATED','DECK_GROUP_END'):
            current_worker.clear()
        if who and event=='DECK_CHARACTER_ATTACHED':
            current_worker.pop(who,None)
        if who and event in ('DECK_CREW_WORK','VEHICLE_STAIR_WORK','DECK_CHARACTER_PATH','DECK_CHARACTER_END'):
            counters=work_periods.choices(row)
            if all(k in counters for k in ('looseQueries','looseDirect','looseItems','sources','found','stores','available')):
                prior=current_worker.get(who)
                if (counters['looseDirect']<=counters['looseQueries'] and counters['found']<=counters['sources']
                        and counters['available']<=counters['stores']):
                    if not prior or any(counters[k]<prior.get(k,0) for k in counters):
                        prior=dict(character=who,firstSampleUTC=time)
                        supplier_intervals.append(prior)
                        current_worker[who]=prior
                    prior.update(counters,lastSampleUTC=time,
                                 gridFallbacks=counters['looseQueries']-counters['looseDirect'])
            if event=='DECK_CHARACTER_END':
                current_worker.pop(who,None)
        if event in ('VEHICLE_STAIR_DEPLOY','VEHICLE_STAIR_OPEN','VEHICLE_STAIR_RETRACT',
                     'DECK_GROUP_END','DECK_GROUP_ACTIVATED','DECK_LOAD_ENTER'):
            for item in pending.values():
                item['boundary'] = event
            pending.clear()
            boundaries += 1
        if who and event == 'DECK_CREW_WORK' and (row.get('pulse') == 'urgent' or row.get('idleReview')=='1'
                                                    or row.get('sourceRetry')=='1' or row.get('localRetry')=='1' or row.get('earlyReview')=='1'):
            if who in pending:
                pending[who]['boundary'] = 'retry'
            item = dict(character=who, requestUTC=time, isolated=row.get('isolated')=='1', firstPath=None, firstFacility=None, firstOutputRise=None,
                        stockStation=row.get('stockStation') if row.get('stockReview')=='1' or row.get('idleReview')=='1' else None,
                        sourceRetry=row.get('sourceRetry')=='1', nativeLists=row.get('nativeLists'),
                        localRetry=row.get('localRetry')=='1', localMonitor=row.get('localMonitor'),
                        localRetries=row.get('localRetries'), decision=row.get('decision'),
                        earlyReview=row.get('earlyReview')=='1', transition=row.get('transition'), trigger=row.get('event'),
                        islandLists=row.get('islandLists'), choicesAtReview=work_periods.choices(row),
                        idleReview=row.get('idleReview')=='1', materialReady=row.get('materialReady')=='1',
                        materialStanding=row.get('materialStanding')=='1', materialChecked=row.get('materialChecked'), materialRepeat=row.get('materialRepeat')=='1',
                        materialSource=row.get('materialSource') if row.get('materialReady')=='1' else None,
                        materialStamp=row.get('materialStamp') if row.get('materialReady')=='1' else None,
                        firstStationRise=None, firstStationDeposit=None,
                        machineAddedBefore=row.get('machineAdded'), machineAddedSince=None, boundary=None)
            pending[who] = item
            attempts.append(item)
        if who in pending:
            item = pending[who]
            if event == 'DECK_CHARACTER_PATH' and row.get('accepted') == '1' and not item['firstPath']:
                item['firstPath'] = row
            if event == 'DECK_WORK_CYCLE' and row.get('state') in ('approach','stationary','near_goal'):
                if not item['firstFacility']:
                    item['firstFacility'] = row
                if row.get('outputDelta','').isdigit() and int(row['outputDelta']) > 0 and not item['firstOutputRise']:
                    item['firstOutputRise'] = row
                if (item['stockStation'] and row.get('building')==item['stockStation'] and
                        row.get('outputDelta','').isdigit() and int(row['outputDelta'])>0 and not item['firstStationRise']):
                    item['firstStationRise'] = row
            if event in ('DECK_CREW_WORK','DECK_CHARACTER_END'):
                start, end = item['machineAddedBefore'], row.get('machineAdded')
                if start and end and start.isdigit() and end.isdigit() and int(start)<=int(end):
                    item['machineAddedSince'] = int(end)-int(start)
                if event=='DECK_CHARACTER_END':
                    item['boundary']=event
                    pending.pop(who)
        if event=='DECK_FACTORY_OUTPUT':
            if (all(row.get(k,'').isdigit() for k in ('window','before','after','tick')) and
                    row.get('units','').isdigit() and 0<int(row['units'])<=(1000000 if row.get('farm')=='1' else 1) and
                    int(row['after'])==int(row['before'])+int(row['units']) and
                    row.get('building') and row.get('zone') and row.get('movingShip') in ('0','1')):
                key=(boundaries,row['window'],row['zone'],row['building'],row['movingShip'])
                output=output_windows.setdefault(key,dict(window=row['window'],zone=row['zone'],building=row['building'],
                    moving=row['movingShip']=='1',afterRetract=after_retract,
                    retractId=retract_id if after_retract else None,confirmedBatches=0,confirmedUnits=0,
                    firstConfirmedTick=None,lastConfirmedTick=None,farm=row.get('farm')=='1',batches=0,units=0,firstUTC=time,lastUTC=time,
                    firstTick=int(row['tick']),spanMs=0,maxGapMs=0))
                span=(int(row['tick'])-output['firstTick']) & 0xffffffff
                if span>=output['spanMs']:
                    output['maxGapMs']=max(output['maxGapMs'],span-output['spanMs'])
                    output.update(lastUTC=time,spanMs=span)
                output['units']+=int(row['units'])
                output['batches']+=1
                work_periods.deposit(row,output)
                if after_retract and produced_since(retract_utc,row):
                    output['confirmedBatches']+=1
                    output['confirmedUnits']+=int(row['units'])
                    if output['firstConfirmedTick'] is None:
                        output['firstConfirmedTick']=int(row['tick'])
                    output['lastConfirmedTick']=int(row['tick'])
                # Only associate the station, never attribute production to a crew member.
                for item in pending.values():
                    if item['stockStation']==row['building'] and not item['firstStationDeposit']:
                        item['firstStationDeposit']=row
            else:
                alerts.append(raw[:300])
        if event in ('VEHICLE_STAIR_RETRACT','VEHICLE_STAIR_OPEN','VEHICLE_STAIR_DEPLOY','DECK_LOAD_ENTER','DECK_GROUP_END','DECK_GROUP_ACTIVATED'):
            after_retract = event == 'VEHICLE_STAIR_RETRACT'
            if after_retract:
                retract_utc=time
                retract_id+=1
        if event == 'DECK_WORK_CYCLE' and row.get('outputDelta','').isdigit() and int(row['outputDelta'])>0:
            phases.append((row.get('building'),row.get('movingShip')=='1',after_retract))
        if (event in ('FREE_FLIGHT_STEP_FAILED','FREE_FLIGHT_MEMBER_REJECT','DECK_CARGO_ROLLBACK','DECK_GRID_WAIT',
                      'DECK_SAVE_FAILED','DECK_FACTORY_DROPPED','VEHICLE_MEMBER_SUPPORT_REJECT','DECK_AI_PATH_IMPOSSIBLE') or
            (event=='DECK_CREW_WORK' and row.get('pulse')=='idle') or
            (event in ('VEHICLE_STAIR_OPEN','VEHICLE_STAIR_ROUTE') and row.get('connected')=='0') or
            (event in ('DECK_PLANNER','DECK_ISLAND_NAV','DECK_MACHINES','DECK_DROP','DECK_FACTORY','DECK_HARVEST','DECK_MATERIAL','DECK_GROUND_SOURCE') and row.get('ready')=='0') or
            row.get('notRestored','0')!='0' or row.get('supportRecovered','0')!='0' or row.get('boundsDisabled')=='1' or row.get('stale')=='1' or row.get('ok')=='0' or
            (event=='DECK_LOCAL_SCENE' and (row.get('exactMatches')!=row.get('exactRays') or row.get('status')!='compared'))):
            alerts.append(raw[:300])
    def sums(event,keys):
        rows=events[event]
        return {k:sum(int(x[k]) for x in rows if x.get(k,'').isdigit())
                if any(x.get(k,'').isdigit() for x in rows) else None for k in keys.split()}
    def last(event):
        return events[event][-1] if events[event] else None
    timings={}
    for channel in ['update','capture','collision','overlap','crewCapture','localMotion','physics','visualGrid','pick',
                    'childLookup','colliderCapture','mountCapture','mountCommit','mountVisual','classify']:
        numbers=[]
        for r in events['DECK_FLIGHT_COST']:
            try:
                numbers.append((int(r[channel+'N']),float(r[channel+'AvgUs']),float(r[channel+'MaxUs'])))
            except (KeyError,ValueError):
                continue
        n=sum(t[0] for t in numbers)
        if n:
            timings[channel]={'n':n,'avgUs':round(sum(a*b for a,b,_ in numbers)/n,2),'maxUs':max(c for _,_,c in numbers)}
    return dict(build=build,fromUTC=session[0].split()[0],toUTC=session[-1].split()[0],
        workPeriods=work_periods.periods,stairWork=work_periods.handoffs,
        loads=events['DECK_LOAD_BUILDINGS'],saved=events['DECK_SAVE_PREPARED'],
        travel=last('DECK_GROUP_END'),flightCommands=len(events['FREE_FLIGHT_BEGIN']),
        lastFlightTick=last('FREE_FLIGHT_TICK'),workSamples=len(events['DECK_WORK_CYCLE']),
        factory=last('DECK_FACTORY'),harvest=last('DECK_HARVEST'),factoryWindows=list(output_windows.values()),
        outputRisesInMotion=Counter(b for b,m,_ in phases if m),
        outputRisesAfterRetract=Counter(b for b,_,r in phases if r),
        openings=events['VEHICLE_STAIR_OPEN'],passageChanges=events['VEHICLE_STAIR_ROUTE'],
        synchronization=dict(final=events['SYNC_BOUNDS_FINAL'],stable=events['SYNC_COVERAGE_STABLE'],
            extended=events['PASSENGER_REVIEW_EXTENDED'],reviews=events['PASSENGER_REVIEW_COMPLETE'],
            stairBatches=events['VEHICLE_STAIR_BATCH']),
        # END is cumulative within one enrolment. Detailed path logs are rate
        # limited, and cannot supply totals for a crew still active at EOF.
        completedRoutes=sums('DECK_CHARACTER_END',
            'requests accepted rejected startMiss goalMiss cachedMiss invalidGoal nativeFail supportedStart footingChecks footingVerified sameSpot'),
        routeIssues=[r for r in events['DECK_CHARACTER_END'] if r.get('rejected','0')!='0' or
            r.get('supportedStart','0')!='0' or r.get('sameSpot','0')!='0'],
        footingSamples=events['DECK_FOOTING_PROBE'],
        privateHandoffs=events['VEHICLE_STAIR_PRIVATE_HANDOFF'],
        observations={k:len(events[k]) for k in ['VEHICLE_STAIR_OPEN','VEHICLE_STAIR_RETRACT',
            'VEHICLE_STAIR_HANDOFF_KEPT_PRIVATE','VEHICLE_STAIR_HANDOFF_DEFERRED_RELEASE','VEHICLE_COLLISION_STOP','DECK_CARGO_BIND','DECK_CARGO_HEIGHT','DECK_AI_PATH_IMPOSSIBLE']},
        childGridWaits=events['DECK_GRID_WAIT'],childGridRetries=events['DECK_GRID_RETRY'],
        cargoSaved=events['DECK_CARGO_SAVE'],cargoRead=events['DECK_CARGO_LOAD'],cargoRecovery=events['DECK_CARGO_RECOVERY'],
        buildPreviews=sum(r.get('preview')=='1' for r in events['DECK_MOUNT_VISUAL']),
        windows=len(events['DECK_FLIGHT_COST']),timing=timings,
        frameCounterWindows=sum(all(r.get(k,'').isdigit() for k in ('busyFrames','limitedFrames'))
                                for r in events['DECK_FLIGHT_COST']),
        reads=sums('DECK_FLIGHT_COST','spanChecks spanQueries spanHits spanEvictions taskChecks taskQueries taskHits taskEvictions'),
        roster=sums('DECK_LOCAL_COST','rosterBound rosterRenewed rosterCached rosterWorld rosterTasks '
                    'rosterSingle rosterLists rosterForeignLists rosterSame rosterChanged rosterScopeLoss rosterLocal '
                    'rosterReaderHit rosterReaderMiss rosterReaderStale rosterEntry rosterDirty rosterHost '
                    'rosterDuplicate rosterScope rosterRevision rosterUntracked rosterAudit rosterForce'),
        mountSample=last('DECK_MOUNT_VISUAL'),
        materialSweeps=events['DECK_MATERIAL_SWEEP'],
        materialTotals=sums('DECK_MATERIAL_SWEEP','passes reads shortened'),
        collision=sums('DECK_FLIGHT_COST','movedSteps selfShapes otherShapes triggerShapes incompleteQueries boundsFast boundsFallback boundsChecks boundsDisabled approachSteps busyFrames limitedFrames anchoredFeet walkingFeet'),
        local=sums('DECK_LOCAL_COST','steps boundsExternal boundsBlocked boundsOwner boundsEmpty boundsOverflow boundsBudget routeReused routeWrites routeUnchanged taskReused stationGoals stationNative stationTasks stationFeet crewSkipped angleReused angleRebased angleSkipped rigidReused rigidRebased rigidSkipped supportFull supportLearned supportDirect supportIsland supportFallback supportRecovered supportAcquire supportMatched supportConflict innerBuilt innerShapes innerUnknown innerDirect innerAudit innerRejected innerFallback innerFailed cargoIntegrated cargoRotations cargoSubsteps cargoNativeStep cargoRenewed cargoRenewLocal cargoRenewChecks cargoDirect cargoChecks cargoRejected cargoCorrected cargoSlope cargoSpin cargoPairTests cargoPairHits cargoGroupTests cargoGroups cargoGroupBodies cargoGroupLinks'),
        picks=sums('DECK_FLIGHT_DEFERRAL_FLUSH','island pickRays shapeTests pickHits pickBusy localRays convexPicks localMisses directNormals warmRays warmShapes replayRays restoredActors survivors notRestored stale preciseChecks preciseUsed preciseDisabled'),
        planner=last('DECK_PLANNER'),islandNav=events['DECK_ISLAND_NAV'],
        looseSupply=last('DECK_LOOSE_SUPPLY'),resourceChoice=last('DECK_RESOURCE_CHOICE'),jobTarget=last('DECK_JOB_TARGET'),
        deliveryTarget=last('DECK_DELIVERY_TARGET'),scoreTarget=last('DECK_SCORE_TARGET'),
        conditionTarget=last('DECK_CONDITION_TARGET'),
        actionTarget=last('DECK_ACTION_TARGET'),transportTarget=last('DECK_TRANSPORT_TARGET'),
        flightValidation=dict(
            failedSteps=Counter(r.get('reason','?') for r in events['FREE_FLIGHT_STEP_FAILED']),
            rejectedMembers=Counter(r.get('character','?') for r in events['FREE_FLIGHT_MEMBER_REJECT']),
            rejectedStarts=Counter(r.get('reason','?') for r in events['FREE_FLIGHT_REJECTED']),
            sources=events['DECK_SHAPE_SOURCE'],stationSamples=events['DECK_STATION_SUPPORT']),
        combat=dict(status=last('DECK_COMBAT'),samples=Counter(e['event'] for e in combat),
                    terminalStates=Counter(e.get('state','?') for e in combat if e['event']=='END'),
                    events=combat),
        collisionStrings=last('DECK_COLLISION_STRINGS'),collisionStringSamples=string_samples,
        supplierSamples=supplier_intervals,
        machines=last('DECK_MACHINES'),attempts=attempts,idleStationEvents=len(events['DECK_IDLE_STATION']),
        groundSource=last('DECK_GROUND_SOURCE'),material=last('DECK_MATERIAL'),materialLinks=events['DECK_MATERIAL_LINK'],
        completedCrew=sums('DECK_CHARACTER_END','machineCalls machineAdded machinePresent machineSkipped machineLocal machineExecuting machineIneligible machineForeign machineMixed machinePartial groundSources groundOutside groundFixed groundChecked groundRejected localFace localSweep faceChecked faceRejected sweepChecked sweepRejected slopeUsed slopeChecked slopeRejected sightUsed sightChecked sightRejected sightFallback localCross crossChecked crossRejected corridorUsed corridorChecked corridorRejected wallsUsed wallsChecked wallsRejected slideUsed slideChecked slideRejected crowdOpen crowdContact crowdFloors crowdFallback crowdChecked crowdRejected guideCopies guideKept guideLine guideTurns guideFallback guideChecked guideRejected'),
        pathSamples=Counter(r['fixedWorld'] for r in events['DECK_CHARACTER_PATH']
                            if r.get('accepted')=='1' and 'fixedWorld' in r),
        pulses=[r for r in events['DECK_CREW_WORK'] if r.get('phase')=='monitor'],
        audits=events['DECK_LOCAL_SCENE'],reviewCount=len(alerts),review=alerts[:32])


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    parser.add_argument('--version')
    opts=parser.parse_args()
    print(json.dumps(report(opts.log.read_text(encoding='utf-8-sig',errors='replace').splitlines(),opts.version),indent=2))
