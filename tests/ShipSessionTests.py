"""Self-contained parser regression. No game or player files required."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from report_ship_session import report
lines=['T0 FloatingBaseMovementLab 0.0.46.87 loaded','T0 DECK_GROUP_END passengers=6 shifts=7591',
       'T0 DECK_WORK_CYCLE movingShip=1 building=3:1 outputDelta=1']
base=report(lines)
assert base['travel']['shifts']=='7591' and base['local']['steps'] is None
assert base['outputRisesInMotion']=={'3:1':1}
test=report(lines+['T1 FloatingBaseMovementLab 0.0.46.92 loaded','T2 DECK_LOCAL_COST steps=45 routeReused=101 taskReused=15 angleReused=78 angleRebased=13 angleSkipped=1 rigidReused=618 supportFull=50 supportDirect=74','T3 VEHICLE_STAIR_RETRACT','T4 DECK_WORK_CYCLE movingShip=0 building=9:9 outputDelta=2','T5 DECK_FLIGHT_COST updateN=20 updateAvgUs=180.5 updateMaxUs=800.2 boundsDisabled=1','T6 DECK_CARGO_ROLLBACK','T7 DECK_LOCAL_SCENE status=partial','T8 DECK_FLIGHT_DEFERRAL_FLUSH pickRays=22 localRays=7 convexPicks=3 localMisses=1 directNormals=4 warmRays=13 replayRays=7 restoredActors=64 survivors=0 notRestored=0','T9 DECK_WORK_CYCLE movingShip=1'])
assert test['build']=='0.0.46.92' and test['travel'] is None and test['local']['routeReused']==101
assert test['outputRisesAfterRetract']=={'9:9':1} and not test['outputRisesInMotion']
assert test['reviewCount']==3 and test['timing']['update']['n']==20 and test['picks']['localRays']==7
assert report(lines+['T9 FloatingBaseMovementLab 0.0.46.92 loaded'],'0.0.46.87')==base
assert test['local']['angleReused']==78 and test['local']['angleSkipped']==1 and test['local']['rigidReused']==618 and base['local']['angleRebased'] is None
assert test['picks']['convexPicks']==3 and test['picks']['localMisses']==1 and base['picks']['localMisses'] is None
assert test['local']['supportDirect']==74 and test['picks']['directNormals']==4
assert report(lines+['T7 DECK_LOCAL_COST supportRecovered=5'])['reviewCount']==1
assert base['local']['supportRecovered'] is None
carry=report(lines+['T7 DECK_LOCAL_COST supportMatched=42 supportConflict=2 supportAcquire=9',
                    'T8 DECK_LOCAL_COST supportMatched=9 supportConflict=0 supportAcquire=3'])['local']
assert (carry['supportMatched'],carry['supportConflict'],carry['supportAcquire'])==(51,2,12)
assert test['picks']['replayRays']==7 and base['picks']['replayRays'] is None
assert test['picks']['restoredActors']==64 and base['picks']['notRestored'] is None
partial=report(lines+['T8 DECK_FLIGHT_DEFERRAL_FLUSH restoredActors=54 survivors=54 notRestored=10'])
assert partial['picks']['survivors']==54 and partial['picks']['notRestored']==10 and partial['reviewCount']==1
stage=report(lines+['T8 PASSENGER_REVIEW_COMPLETE fast=1 elapsed=0.57',
    'T8 VEHICLE_STAIR_BATCH batch=1 count=4 elapsed=0.7',
    'T9 DECK_FOOTING_PROBE character=11:9 verified=1',
    'T9 DECK_CHARACTER_PATH accepted=0 character=11:9 suppressed=20',
    'T9 DECK_CHARACTER_END character=11:9 rejected=21 startMiss=20 goalMiss=1 supportedStart=1 sameSpot=0',
    'T9 DECK_CHARACTER_END character=15:9 rejected=0 startMiss=0 goalMiss=0 supportedStart=0 sameSpot=1'])
assert stage['synchronization']['reviews'][0]['elapsed']=='0.57' and stage['synchronization']['stairBatches'][0]['count']=='4'
assert len(stage['footingSamples'])==1 and len(stage['routeIssues'])==2
assert stage['completedRoutes']['startMiss']==20 and stage['completedRoutes']['sameSpot']==1
assert base['completedRoutes']['startMiss'] is None
print('PASS synchronization stages, route totals, separate sampled footing and missing counters')
print('PASS synthetic session split, missing samples, partial audits, alert flags, and stair handoff')
from report_ship_journey import journey
boot='T0 FloatingBaseMovementLab 0.0.46.92 loaded'
save='T1 DECK_SAVE_PREPARED slot=My Ship present=1 passengers=6 seeds=1 buildings=91'
enter='T2 DECK_LOAD_ENTER slot=My Ship'
buildings='T3 DECK_LOAD_BUILDINGS bound=91 total=91 pending=0'
done='T4 DECK_LOAD_COMPLETE passengers=6 skipped=0 unloaded=0 timedOut=0'
trip=journey(lines+[boot,'T0 VEHICLE_STAIR_RETRACT','T0 DECK_WORK_CYCLE movingShip=1 building=9:4 outputDelta=2',
    'T0 VEHICLE_STAIR_OPEN','T0 DECK_WORK_CYCLE movingShip=1 building=9:4 outputDelta=2',save,
    boot,enter,buildings,done,'T5 DECK_MOUNT_VISUAL preview=1 markers=0 maxLocalGapAfter=0'])
assert len(trip['sessions'])==2 and trip['sessions'][0]['afterRetract'][0]['risesWhileMoving']==1
assert trip['sessions'][1]['mountsInPreview'][0]['residual'] is None
assert trip['reloads'][0]['buildingCountsMatch'] and trip['reloads'][0]['passengerCountsMatch']
assert journey([boot,save,enter,buildings.replace('bound=91','bound=90'),done])['reloads'][0]['buildingCountsMatch'] is False
for boundary in (['T1 DECK_SAVE_FAILED: missing'],lines,[]):
    sample=journey([boot,save]+boundary+[boot,enter if boundary else enter+'!',buildings,done])
    assert sample['reloads'][0]['buildingCountsMatch'] is None
assert not journey([boot,save,enter,buildings])['reloads'][0]['complete']
print('PASS journey: slot, restart, version, failed save, incomplete load, missing building, preview and work windows')

from report_idle_crew import trace
sample = [
    'T0 FloatingBaseMovementLab 0.0.46.191 loaded',
    'T1 DECK_WORK_TRACE verified=1 choose=1 source=1 store=1 requirements=1 walls=1',
    'T2 VEHICLE_STAIR_RETRACT',
    'T3 DECK_CREW_WORK character=10:99 enabled=1 assigned=1 planning=1 manual=0 moving=0 action=0 '
    'goal=0 protected=0 choosing=0 accepted=7 rejected=1 searches=5 choices=20 goals=3 walkDenied=1',
    'T4 VEHICLE_STAIR_WORK phase=before_deploy character=10:99 private=1 task=none moving=0 '
    'accepted=7 rejected=1 choices=32 goals=3 walkDenied=5',
    'T5 VEHICLE_STAIR_DEPLOY',
    'T6 DECK_CHARACTER_PATH character=10:99 accepted=1 requests=9',
    'T7 VEHICLE_STAIR_WORK phase=before_release character=10:99 private=1 task=1 moving=1 '
    'accepted=8 rejected=1 choices=34 goals=4 walkDenied=5',
    'T8 VEHICLE_STAIR_OPEN',
]
attempt = trace(sample)[0]
idle = attempt['idle']['10:99']
assert attempt['probes']['choose']=='1' and idle['firstPrivatePath']['time']=='T6'
assert idle['fromIdleSample']==dict(choices=12,goals=0,accepted=0,rejected=0,walkDenied=4)
assert idle['duringDeploy']==dict(choices=2,goals=1,accepted=1,rejected=0,walkDenied=0)
assert trace(sample[:7]+['T6 DECK_CHARACTER_ATTACHED character=10:99']+sample[7:])[0]['idle']['10:99']['duringDeploy'] is None
assert trace([s.replace('choices=34','choices=1') for s in sample])[0]['idle']['10:99']['duringDeploy'] is None
assert trace([s.replace('manual=0','manual=1') for s in sample])[0]['idle']=={}
assert trace(sample+[sample[0]])==[]
rebake = 'T3 VEHICLE_DECK_NAVMESH_REBAKED passengers=21'
assert trace(sample[:4]+[rebake]+sample[4:])[0]['idle']=={}
review = sample[3].replace('choices=20','choices=2').replace('goals=3','goals=0')
after = trace(sample[:4]+[rebake,review]+sample[4:])[0]['idle']['10:99']
assert len(after['samples'])==1 and after['fromIdleSample']['choices']==30
assert trace(sample[:7]+[rebake]+sample[7:])[0]['idle']['10:99']['duringDeploy'] is None
interior = 'T6 VEHICLE_STAIR_INTERIOR_REBAKE remaining=11'
assert trace(sample[:7]+[interior]+sample[7:])[0]['idle']['10:99']==idle
local = trace([s.replace('choices=20','wallDenied=3 wallLocal=2 choices=20')
               .replace('choices=32','wallDenied=13 wallLocal=10 choices=32') for s in sample])[0]
delta = local['idle']['10:99']['fromIdleSample']
assert delta['wallDenied']==10 and delta['wallLocal']==8 and 'wallErrors' not in delta
faces = trace([s.replace('choices=20','wallNoFace=1 wallBadFeet=2 wallSplit=0 wallMixedLocal=0 lastWallTarget=951 choices=20')
               .replace('choices=32','wallNoFace=7 wallBadFeet=2 wallSplit=1 wallMixedLocal=5 lastWallTarget=1005 choices=32')
               for s in sample])[0]['idle']['10:99']['fromIdleSample']
assert [faces[k] for k in ('wallNoFace','wallBadFeet','wallSplit','wallMixedLocal')]==[6,0,1,5]
assert 'lastWallTarget' not in faces
areas = trace([s.replace('choices=20','wallSameFloor=2 wallOutside=1 wallMixedUnknown=3 choices=20')
               .replace('choices=32','wallSameFloor=10 wallOutside=1 wallMixedUnknown=4 choices=32')
               for s in sample])[0]['idle']['10:99']['fromIdleSample']
assert [areas[k] for k in ('wallSameFloor','wallOutside','wallMixedUnknown')]==[8,0,1]
print('PASS idle crew: cumulative paths, phase deltas, reattachment, reset, manual order and session boundaries')
