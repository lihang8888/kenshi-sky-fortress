"""Extend RE 46225 content without rebuilding the older hull or editing game data."""
from pathlib import Path
import argparse
import math
import copy
from build_vehicle_records import (GAME, km, overlay, set_field, BUILD_CATEGORY)
import build_sky_hull_mesh as h

MOD = 'FloatingBaseMovementLab.mod'
DESK = 16
PIVOT = -118
PLATFORM_DROP = 22
SHIP = b'100005-FloatingBaseMovementLab.mod'


def sid(n):
    return f'{100000+n}-{MOD}'.encode()


def models(folder):
    folder.mkdir(exist_ok=True,parents=True)
    h.parts.clear()
    for y,drop in [('FBSkyBallYoke',134),('FBSkyBallShort',PLATFORM_DROP)]:
        # Carry the shaft all the way into the console, including tapered hull edges.
        h.cyl(y,(0,6,0),(0,drop+.5,0),1.85,12)
        for height,r in [(7,3),(drop-8,3),(drop-5,4.5),(drop-1,4.5)]:
            h.cyl(y,(0,height,0),(0,height+1,0),r,12)
        for a in range(15,drop-9,14):
            h.cyl(y,(0,a,0),(0,a+1,0),2.25,10)
        h.box(y,0,6.5,0,13,1.6,3.4)
        for sign in (-1,1):
            h.box(y,sign*5.9,3,0,1.4,7,3)
            h.cyl(y,(sign*3.8,0,0),(sign*7,0,0),1.9,12)
            h.cyl(y,(sign*7,0,0),(sign*7.3,0,0),1.2,10)
    b='FBSkyBallGun'
    # Segmented receiver, trunnions, lamp cradle and independent six-tube rotor.
    h.cyl(b,(-4,0,0),(4,0,0),4.1,12)
    for sign in (-1,1):
        h.cyl(b,(sign*4,0,0),(sign*4.7,0,0),3.3,12)
        h.box(b,sign*3.45,0,2,1.2,4.5,4.2)
    h.cyl(b,(0,0,2),(0,0,4.6),3.1,16)
    h.box(b,0,-3.8,2.9,2.6,1.9,4.1)
    rotor='FBSkyBallRotor'
    h.cyl(rotor,(0,0,4.4),(0,0,5.3),2.65,16)
    h.cyl(rotor,(0,0,5),(0,0,10.4),.59,8)
    for i in range(6):
        a=math.pi*i/3
        x,y=1.7*math.cos(a),1.7*math.sin(a)
        def ring(z,r):
            return [(x+r*math.cos(t*math.pi/4),y+r*math.sin(t*math.pi/4),z) for t in range(8)]
        for z0,z1,r in [(5.2,7,.72),(7,11.8,.56),(11.8,13,.68)]:
            h.loft(rotor,ring(z0,r),ring(z1,r),(x,y,(z0+z1)/2))
        h.loft(rotor,ring(7,.72),ring(7,.56),(x,y,6))
        h.loft(rotor,ring(11.8,.56),ring(11.8,.68),(x,y,12.8))
        h.loft(rotor,ring(13,.68),ring(13,.41),(x,y,12))
        h.loft(rotor,ring(13,.41),ring(10,.41),(x,y,11.5),-1)
        h.cap(rotor,ring(10,.41),(0,0,1))
        h.cyl(rotor,(0,0,9.8),(x,y,9.8),.28,6)
    # The crosshead reaches 7.3 units above the pivot. Check the entire
    # pitch sweep, including the rear end of the receiver, below both slabs.
    rotating=[v for key in (b,rotor) for tri in h.parts[key] for v in tri[:3]]
    top=max(y*math.cos(math.radians(i))-z*math.sin(math.radians(i))
            for x,y,z in rotating for i in range(91))
    for slab in (5,10):
        gap=PLATFORM_DROP-slab
        assert gap>max(top,7.3)+2
        print('platform slab',slab,'pivot gap',gap,'crosshead gap',round(gap-7.3,2),
              'min pitch clearance',round(gap-top,2))
    for key,tris in h.parts.items():
        data=h.build_mesh_bytes(tris,key.encode())
        assert b'[MeshSerializer_v1.8]' in data
        (folder/(key+'.mesh')).write_bytes(data)
        print(key,len(tris),'triangles',len(data),'bytes')


def check_clearance():
    # Main deck only. Low platforms now use a short support, so inward
    # firing directions still require the game line-of-sight test.
    angles=[]
    for triangles in h.generate().values():
        for tri in triangles:
            xs,ys,zs=zip(*(tri[:6:2] if len(tri)==7 else tri[:3]))
            if min(ys)<PIVOT:
                for width in (496,424):
                    distance=max(0,min(xs)-width,-width-max(xs))
                    angles.append(math.degrees(math.atan2(PIVOT-min(ys),distance)))
    print('main deck hull depression angle bound %.3f degrees'%max(angles))
    assert max(angles)<8


def build(base,out):
    data=km.desserializar(base.read_bytes())
    orig=copy.deepcopy(data['records'])
    assert data['filetype']==17 and len(orig)==16 and data['mod_version']==46225
    records={r['strid']:r for r in data['records']}
    ship=records[SHIP]
    assert len(ship['instances'])==28
    sources={110:b'47751-rebirth.mod',118:b'2876-gamedata.base',119:b'2875-gamedata.base',112:b'47758-rebirth.mod',
             113:b'47759-rebirth.mod',114:b'47178-Newwworld.mod',115:b'47750-rebirth.mod',
             116:b'2833-gamedata.base'}
    refs={}
    for fn in ['gamedata.base','Newwworld.mod','rebirth.mod']:
        for r in km.desserializar((GAME/'data'/fn).read_bytes())['records']:
            k=r['strid']
            if k in sources.values():
                refs[k]=overlay(refs[k],r) if k in refs else r

    def clone(n,name):
        r=copy.deepcopy(refs[sources[n]])
        r.update(strid=sid(n),name=name.encode(),id=0,mod_data_type=16,instance_count=0)
        data['records'].append(r)
        return r

    def link(r,field,*ids):
        set_field(r,'extra',field,[(sid(i),0,100,0) for i in ids])

    gun=clone(110,'六管鱼叉炮·主甲板')
    rotor=clone(118,'Sky six rotating barrels')
    weapon=clone(119,'Sky six harpoons')
    yaw=clone(112,'Sky ball bearing')
    pitch=clone(113,'Sky ball barrel')
    lamp=clone(114,'Sky ball lamp')
    spot=clone(115,'Sky ball beam')
    desk=clone(116,'Sky ball control')
    set_field(gun,'string','building category',BUILD_CATEGORY)
    set_field(gun,'string','Description','主甲板自由放置。炮手站在炮座后方，六管绕轴旋转，向下方发射鱼叉。需要供电。'.encode())
    set_field(gun,'bool','creates player town',0)
    link(gun,'gun turret',119)
    set_field(weapon,'float','barrel pos Z',13.1)
    set_field(weapon,'long','range',1200)
    set_field(rotor,'filename','phs or mesh',b'.\\data\\buildings\\SkyFortress\\FBSkyBallRotor.mesh')
    set_field(rotor,'float','offset Y',0.)
    set_field(rotor,'float','rotation speed min',1.6)
    set_field(rotor,'float','rotation speed max',8.)
    # The light stays on the non-rolling receiver, beside the powered rotor.
    name,ref,(x,y,z),rotation,children=gun['instances'][0]
    gun['instances']=[(name,ref,(x,0.,z),rotation,children)]
    link(gun,'parts',116,112)
    link(yaw,'parts',113)
    link(pitch,'parts',114,118)
    for r,key,dy in [(yaw,'Yoke',PIVOT-DESK),(pitch,'Gun',0.)]:
        set_field(r,'float','offset Y',dy)
        set_field(r,'float','offset Z',0.)
        set_field(r,'filename','phs or mesh',('.\\data\\buildings\\SkyFortress\\FBSkyBall'+key+'.mesh').encode())
    set_field(spot,'float','radius',620.)
    set_field(spot,'float','variance',0.)
    for key in ['landscape','characters','buildings']:
        set_field(spot,'bool',key,1)
    name,_,pos,q,children=lamp['instances'][0]
    lamp['instances']=[(name,sid(115),pos,q,children)]
    # Keep the original lamp frame relative to the barrel.
    assert math.dist(pos,(0,0,0))>4.6
    desk_light=copy.deepcopy(spot)
    desk_light.update(strid=sid(117),name=b'Sky ball control light')
    data['records'].append(desk_light)
    set_field(desk_light,'long','type',0)
    set_field(desk_light,'float','radius',42.)
    set_field(desk_light,'float','brightness',.55)
    desk['instances']=[(b'sky_console_light',sid(117),(0.,7.,-5.),(1.,0.,0.,0.),[])]
    short=copy.deepcopy(yaw)
    short.update(strid=sid(121),name=b'Sky short bearing')
    set_field(short,'float','offset Y',-float(PLATFORM_DROP))
    set_field(short,'filename','phs or mesh',b'.\\data\\buildings\\SkyFortress\\FBSkyBallShort.mesh')
    low=copy.deepcopy(gun)
    low.update(strid=sid(120),name='六管鱼叉炮·前后平台'.encode())
    set_field(low,'string','Description','前后悬挑炮台平台和后部下层甲板专用。自由旋转放置，请给炮手留出站位。需要供电。'.encode())
    link(low,'parts',116,121)
    data['records'].extend([low,short])
    for k in (b'5359-gamedata.base',b'46044-rebirth.mod'):
        dict(records[k]['extra'])[b'enable buildings'].extend([(sid(110),0,0,0),(sid(120),0,0,0)])
    folder=Path('buildings/SkyFortress')
    data.update(mod_version=46236,record_count=len(data['records']))
    blob=km.serializar(data)
    full=km.desserializar(blob)
    assert km.serializar(full)==blob
    got=verify_battery(full)
    for r in orig:
        v=copy.deepcopy(got[r['strid']])
        if r['typecode']==21:
            assert dict(v['extra'])[b'enable buildings'].pop()[0]==sid(120)
            assert dict(v['extra'])[b'enable buildings'].pop()[0]==sid(110)
        assert v==r,r['name']
    check_clearance()
    models(out/folder)
    (out/MOD).write_bytes(blob)
    print('PASS two free mounts, six live harpoons, Z rotor and separate lamp, 28 old nodes and 16 records retained, v17 roundtrip')


def verify_battery(full):
    got={r['strid']:r for r in full['records']}
    for n in [110]+list(range(112,122)):
        r=got[sid(n)]
        for _,rows in r['extra']:
            for k,*_ in rows:
                assert not k.endswith(MOD.encode()) or k in got
    assert dict(got[sid(110)]['long'])[b'power output']==-9
    assert dict(got[sid(110)]['extra'])[b'gun turret'][0][0]==sid(119)
    assert dict(got[sid(119)]['long'])[b'num shots']==6
    assert dict(got[sid(119)]['filename'])[b'live ammo'].endswith(b'harpoonLive01.mesh')
    assert dict(got[sid(118)]['long'])[b'rotation function']==1
    assert dict(got[sid(118)]['long'])[b'rotation axis']==2
    for n in (110,120):
        assert b'snaps to' not in dict(got[sid(n)]['extra'])
        assert got[sid(n)]['instances'][0][2][1]==0
    assert dict(got[sid(121)]['float'])[b'offset Y']==-PLATFORM_DROP
    assert got[sid(114)]['instances'][0][1]==sid(115)
    assert got[sid(116)]['instances'][0][1]==sid(117)
    assert abs(dict(got[sid(112)]['float'])[b'offset Y']+DESK-PIVOT)<.001
    assert len(got)==27 and len(got[SHIP]['instances'])==28
    return got


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--base',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    args=p.parse_args()
    build(args.base,args.out)
