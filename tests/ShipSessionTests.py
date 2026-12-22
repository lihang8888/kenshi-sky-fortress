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
assert test['picks']['replayRays']==7 and base['picks']['replayRays'] is None
assert test['picks']['restoredActors']==64 and base['picks']['notRestored'] is None
partial=report(lines+['T8 DECK_FLIGHT_DEFERRAL_FLUSH restoredActors=54 survivors=54 notRestored=10'])
assert partial['picks']['survivors']==54 and partial['picks']['notRestored']==10 and partial['reviewCount']==1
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
