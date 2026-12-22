// SPDX-License-Identifier: GPL-3.0-or-later
#include "VehicleDeckTerrain.h"
#include "VehicleAltitude.h"
#include "../tests/fixtures/NativeDeck021.h"
#include "fixtures/UserDeck453.h"
#include <cstdio>
#include <stdexcept>
using namespace LandingGeometry;
static void Check(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
static std::vector<Triangle> Flat(double size,double height)
{
    std::vector<Triangle> t;t.push_back(Triangle(Vector(-size,height,-size),Vector(size,height,-size),Vector(size,height,size)));
    t.push_back(Triangle(Vector(-size,height,-size),Vector(size,height,size),Vector(-size,height,size)));return t;
}
static unsigned int randomState=7;
static double Random() { randomState=randomState*1664525U+1013904223U;return (randomState&65535)/65535.0; }
int main()
{
    try
    {
        const Vector saved(-35021.0859375,1423.3524169921875,17037.501953125);
        Vector center;VehicleDeckTerrain::Envelope sky;Bounds footprint;
        Check(sky.beginSky(saved,-0.27176392,0,-0.96236396,0,center) &&
            center.x==saved.x && center.z==saved.z && center.y==saved.y+16,"4628 sky centre without navigation");
        Check(sky.sweptBounds(saved,0,Vector(),0,footprint) && footprint.contains(center) &&
            footprint.x1-footprint.x0>1100 && footprint.z1-footprint.z0>1200,"4628 rotated slab");
        Check(sky.sweptBounds(saved,0.7,Vector(),0,footprint),"yaw must not rotate an already enlarged bounding box");
        Check(fabs(sky.minimumRoot(1000)-(1000+FLOOR_GAP))<1e-6 &&
            !sky.above(saved,Vector(0,-10,0),saved.y-5),"slab bottom protected exactly once");
        const double presets[]={60,200,450};
        for(int p=0;p<3;++p)
        {
            double target=0;
            Check(VehicleAltitude::RootForDeckHeight(center.y-saved.y,866.35,presets[p],target) &&
                fabs(target+16-866.35-presets[p])<1e-6,"requested deck AGL converted to root once");
        }
        Check(!sky.beginSky(saved,1,0.1,0,0,center) && !sky.beginSky(saved,0,0,0,0,center),"unverified sky attitude");
        std::vector<Triangle> floors=Flat(40,80);floors.push_back(Triangle(Vector(-5,-200,40),Vector(5,-200,40),Vector(5,80,60)));
        floors.push_back(Triangle(Vector(-1,150,-1),Vector(1,150,-1),Vector(1,150,1)));
        Check(VehicleDeckTerrain::MainDeck(floors) && floors.size()==2,"stairs/footing/roof replaced load-bearing main deck");
        VehicleDeckTerrain::Envelope envelope;Check(envelope.begin(floors,Vector()),"main deck envelope failed");Bounds swept;
        Check(envelope.sweptBounds(Vector(),0,Vector(10,0,0),0.02,swept) && envelope.above(Vector(),Vector(),50),
            "deep foundation still blocks deck with30 units terrain clearance");
        Check(!envelope.above(Vector(),Vector(0,-40,0),50),"main deck can descend through terrain");
        Check(!envelope.sweptBounds(Vector(1000,0,0),0,Vector(),0,swept),"uncaptured region granted terrain exemption");
        Check(!envelope.sweptBounds(Vector(),0,Vector(),0.5,swept),"unbounded angular sweep accepted");
        for(int test=0;test<1000;++test)
        {
            const Vector current((Random()-0.5)*20,Random()*10,(Random()-0.5)*20),motion((Random()-0.5)*5,(Random()-0.5)*5,(Random()-0.5)*5);
            const double angle=(Random()-0.5)*6,turn=(Random()-0.5)*0.2;
            Check(envelope.sweptBounds(current,angle,motion,turn,swept),"bounded rigid deck envelope refused");
            for(int step=0;step<=100;++step)
            {
                const double fraction=step/100.0,a=angle+turn*fraction;
                for(size_t i=0;i<floors.size();++i)
                {
                    const Vector vertices[3]={floors[i].a,floors[i].b,floors[i].c};
                    for(int j=0;j<3;++j)
                    {
                        const Vector& v=vertices[j];const Vector p=current+motion*fraction+Vector(cos(a)*v.x+sin(a)*v.z,v.y,-sin(a)*v.x+cos(a)*v.z);
                        Check(swept.contains(p),"intermediate translating/yawing deck corner escaped terrain proof");
                    }
                }
            }
        }
        std::vector<Triangle> terrain;
        for(int z=-32;z<32;++z) for(int x=-32;x<32;++x)
        {
            const Vector a(x*10,20+Random()*10,z*10),b(x*10+10,20+Random()*10,z*10),c(x*10+10,20+Random()*10,z*10+10),d(x*10,20+Random()*10,z*10+10);
            terrain.push_back(Triangle(a,b,c));terrain.push_back(Triangle(a,c,d));
        }
        Terrain ground;ground.assign(terrain);unsigned int worst=0;
        for(int test=0;test<200;++test)
        {
            Bounds query;const double x=(Random()-0.5)*400,z=(Random()-0.5)*400;
            query.add(Vector(x,0,z));query.add(Vector(x+40,0,z+40));double peak=0;unsigned int visits=0;
            Check(ground.maximumHeight(query,peak,visits),"bounded local terrain BVH peak unavailable");worst=(std::max)(worst,visits);
            for(int i=0;i<50;++i)
            {
                double sampled=0;Check(ground.height(Vector(x+Random()*40,0,z+Random()*40),sampled) && peak>=sampled,
                    "terrain peak underestimated continuous solid surface");
            }
            Check(visits<2048,"local terrain query ignored explicit budget");
        }
        // A broad diagonal footprint is the expensive case for large ships.
        terrain.clear();
        for(int z=-44;z<44;++z) for(int x=-44;x<44;++x)
        {
            const Vector a(x*25,210+0.25*x+0.125*z,z*25);
            const Vector b=a+Vector(25,.25,0),d=a+Vector(0,.125,25),c=b+d-a;
            terrain.push_back(Triangle(a,b,c));terrain.push_back(Triangle(a,c,d));
        }
        ground.assign(terrain);
        unsigned int largeWorst=0;
        for(int degree=0;degree<=90;++degree)
        {
            const double yaw=degree*0.017453292519943;
            VehicleDeckTerrain::Envelope e;Vector reference;Bounds footprint;
            Check(e.beginSky(Vector(0,661.758,0),cos(yaw*.5),0,sin(yaw*.5),0,reference) &&
                e.sweptBounds(e.root,0,Vector(),0,footprint),"expanded deck terrain bounds");
            double upper=0;unsigned int used=0;
            const bool ok=ground.maximumHeight(footprint,upper,used);
            if(!ok) std::printf("Sky footprint failed heading=%d visits=%u\n",degree,used);
            Check(ok && upper>=210 && upper<230,"expanded deck terrain capacity");
            largeWorst=(std::max)(largeWorst,used);
        }
        std::printf("PASS 15488 terrain triangles at 91 SkyFortress headings, peak visits %u\n",largeWorst);
        // A remote mountain must not poison all permission queries in a cache.
        terrain=Flat(20,0);terrain.push_back(Triangle(Vector(100,1000,100),Vector(110,1000,100),Vector(110,1000,110)));
        ground.assign(terrain);Bounds local;local.add(Vector(-10,0,-10));local.add(Vector(10,0,10));double peak=0;unsigned int visits=0;
        Check(ground.maximumHeight(local,peak,visits) && peak==0,"remote mountain falsely blocks current deck footprint");
        // Native platform/stair mesh still retains true low entry points while
        // only the broad upper load-bearing deck constrains landing clearance.
        const float identity[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};Deck native;
        Check(Extract(NativeDeckFixture::Mesh(),identity,native),"actual deck fixture extraction failed");
        const size_t before=native.floors.size();const Vector entry=native.entries[0].point;
        Check(VehicleDeckTerrain::MainDeck(native.floors) && native.floors.size()<before && native.entries[0].point.y==entry.y,
            "main deck filtering removed stair entrance identity");
        std::vector<Triangle> actual;double low=DBL_MAX;
        for(size_t i=0;i<sizeof(UserDeck453)/sizeof(UserDeck453[0]);++i)
        {
            const double* p=UserDeck453[i];actual.push_back(Triangle(Vector(p[0],p[1],p[2]),Vector(p[3],p[4],p[5]),Vector(p[6],p[7],p[8])));
            low=(std::min)(low,(std::min)(p[1],(std::min)(p[4],p[7])));
        }
        Check(actual.size()==56 && VehicleDeckTerrain::MainDeck(actual) && actual.size()==49,"actual user tilted platform did not retain full dominant deck plane");
        VehicleDeckTerrain::Envelope actualEnvelope;Check(actualEnvelope.begin(actual,Vector()) && actualEnvelope.floorY-low>39,
            "actual deep stair/footing remains the user platform terrain collision baseline");
        std::printf("PASS VehicleDeckTerrain: foundations/stairs excluded from main plane; descent/unknown/turn limits;1000 continuous rigid envelopes;8192 terrain BVH/200 local peak oracles(worst%u visits);remote mountain isolation;actual native entry retained\n",worst);return 0;
    }
    catch(const std::exception& e) { std::printf("FAIL VehicleDeckTerrain: %s\n",e.what());return 1; }
}
