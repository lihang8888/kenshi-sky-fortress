// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <cmath>
#include <float.h>
#include <iomanip>
#include <sstream>
#include <string>
#include "MovementControls.h"

namespace VehicleViewport
{
    struct Marker
    {
        double x,y;
        bool edge;
        int direction;
        Marker() : x(0.5),y(0.5),edge(false),direction(0) {}
    };
    // Homogeneous clip coordinates from the current Ogre camera. Keep markers
    // inside the viewport, including behind-camera and near-plane positions.
    inline bool Project(double x,double y,double w,Marker& out)
    {
        if(!_finite(x) || !_finite(y) || !_finite(w)) return false;
        const double divisor=fabs(w)>0.00001?fabs(w):0.00001;
        double dx=x/divisor,dy=-y/divisor;
        const bool front=w>0.00001;
        out.edge=!front || fabs(dx)>0.88 || fabs(dy)>0.82;
        if(out.edge)
        {
            const double nx=fabs(dx)/0.88,ny=fabs(dy)/0.82;
            double scale=nx>ny?nx:ny;
            if(scale<0.00001) { dx=0;dy=0.82;scale=1; }
            dx/=scale;dy/=scale;
        }
        const double pi=3.14159265358979323846;
        out.direction=static_cast<int>(std::floor((std::atan2(dy,dx)+2*pi+pi/8)/(pi/4)))%8;
        out.x=(dx+1)*0.5;out.y=(dy+1)*0.5;
        return _finite(out.x) && _finite(out.y);
    }

    // Kenshi rebases scene rendering without rebasing game-world coordinates.
    // Its native worldToScreenRel subtracts SceneManager::getRelativeOrigin
    // before applying the renderer's view/projection matrices. Subtract in
    // double precision, then project without losing homogeneous W behind us.
    template<class Matrix> bool ProjectWorld(const MovementControls::Vector& world,
        const MovementControls::Vector& origin,const Matrix& view,const Matrix& projection,Marker& out)
    {
        if(!world.finite() || !origin.finite()) return false;
        const MovementControls::Vector relative=world-origin;
        const double p[4]={relative.x,relative.y,relative.z,1};
        double camera[4]={0,0,0,0},clip[4]={0,0,0,0};
        for(int row=0;row<4;++row) for(int col=0;col<4;++col) camera[row]+=view[row][col]*p[col];
        for(int row=0;row<4;++row) for(int col=0;col<4;++col) clip[row]+=projection[row][col]*camera[col];
        return Project(clip[0],clip[1],clip[3],out);
    }

    // Pivot is at the roof center, so the bottom is two half-heights away.
    // A sphere around all eight corners keeps reset framing safe at any yaw.
    inline double HullRadius(double x,double y,double z)
    {
        if(!_finite(x) || !_finite(y) || !_finite(z) || x<0 || y<0 || z<0) return 0;
        return std::sqrt(x*x+4*y*y+z*z);
    }
    // Shortest yaw-only correction, with a bounded per-frame angular change.
    inline double RearCorrection(double current,double target,double elapsed)
    {
        if(!_finite(current) || !_finite(target) || !_finite(elapsed) || elapsed<=0) return 0;
        const double pi=3.14159265358979323846;
        double error=std::fmod(target-current+pi,2*pi);if(error<0) error+=2*pi;error-=pi;
        const double dt=elapsed<0.1?elapsed:0.1;
        const double step=error*(1-std::exp(-3*dt)),limit=0.7853981634*dt;
        return step<-limit?-limit:(step>limit?limit:step);
    }
    inline double FrameDistance(double radius,double fovy,double aspect,double nearClip)
    {
        if(!_finite(radius) || radius<0) radius=0;
        if(!_finite(fovy) || fovy<0.1 || fovy>3) fovy=0.7853981634;
        if(!_finite(aspect) || aspect<0.1 || aspect>10) aspect=1;
        if(!_finite(nearClip) || nearClip<0 || nearClip>10000) nearClip=1;
        const double vertical=fovy*0.5,horizontal=std::atan(std::tan(vertical)*aspect);
        const double halfAngle=vertical<horizontal?vertical:horizontal;
        const double fit=radius*1.15/std::sin(halfAngle)+nearClip+10;
        return fit>80?fit:80;
    }

    struct WaypointVisual
    {
        double beaconScale,pillarRadius,arrowAlpha,beamAlpha,pulse;
        int distanceTier,reticleSizePx;
        WaypointVisual()
            : beaconScale(1.35),pillarRadius(0.45),arrowAlpha(1.0),beamAlpha(0.40),pulse(0.0),
              distanceTier(0),reticleSizePx(0) {}
    };

    inline WaypointVisual ComputeWaypointVisual(double camDist,double remainingDist,double pulseAgeSec)
    {
        WaypointVisual out;
        const double cd=(_finite(camDist) && camDist>=0.0)?camDist:0.0;
        const double rem=(_finite(remainingDist) && remainingDist>=0.0)?remainingDist:0.0;
        const double age=(_finite(pulseAgeSec) && pulseAgeSec>=0.0)?pulseAgeSec:10.0;

        const double t=(age<0.45)?(1.0-age/0.45):0.0;
        out.pulse=t*t;

        const double arrivalFade=(rem<=8.0)?0.0:(rem<28.0?(rem-8.0)/20.0:1.0);
        out.arrowAlpha=arrivalFade;

        const double baseBeacon=(std::max)(0.65,(std::min)(7.5,0.55+cd*0.00055));
        out.beaconScale=baseBeacon*(1.0+0.25*out.pulse);

        const double basePillar=(std::max)(0.28,(std::min)(2.2,0.22+cd*0.00018));
        out.pillarRadius=basePillar*(1.0+0.30*out.pulse);

        const double beamDistFade=(cd<=6000.0)?1.0:(cd>=18000.0?0.55:1.0-0.45*(cd-6000.0)/12000.0);
        const double rawAlpha=(0.50+0.24*out.pulse)*arrivalFade*beamDistFade;
        out.beamAlpha=(std::max)(0.0,(std::min)(0.78,rawAlpha));

        out.distanceTier=(cd<1500.0)?0:(cd<5000.0?1:2);
        out.reticleSizePx=0;
        return out;
    }

    inline const wchar_t* DirectionArrow(int dir)
    {
        static const wchar_t* kArrows[8]={L"→",L"↘",L"↓",L"↙",L"←",L"↖",L"↑",L"↗"};
        const int idx=((dir%8)+8)%8;
        return kArrows[idx];
    }

    inline MovementControls::Vector SelectWaypointAnchor(
        const MovementControls::Vector& goal,
        const MovementControls::Vector& clickSurface,
        bool hasSurface)
    {
        if(hasSurface && clickSurface.finite() &&
           fabs(clickSurface.x-goal.x)<=30.0 && fabs(clickSurface.z-goal.z)<=30.0)
            return clickSurface;
        return goal;
    }

    inline MovementControls::Vector ClampHitToWaterPlane(
        const MovementControls::Vector& rayOrigin,
        const MovementControls::Vector& rayDir,
        const MovementControls::Vector& hitPoint,
        double waterLevel=100.0)
    {
        if(!hitPoint.finite()) return hitPoint;
        if(hitPoint.y>=waterLevel) return hitPoint;
        if(rayOrigin.finite() && rayDir.finite() && rayDir.y<-1e-4 && rayOrigin.y>=waterLevel)
        {
            const double t=(waterLevel-rayOrigin.y)/rayDir.y;
            if(_finite(t) && t>0.0 && t<200000.0)
            {
                MovementControls::Vector w=rayOrigin+rayDir*t;
                w.y=waterLevel;
                if(w.finite()) return w;
            }
        }
        return MovementControls::Vector(hitPoint.x,waterLevel,hitPoint.z);
    }

    inline double ComputeBeaconHeight(double anchorY,double goalY,double shipY)
    {
        if(!_finite(anchorY)) return 240.0;
        double topY=anchorY+240.0;
        if(_finite(goalY) && goalY+80.0>topY) topY=goalY+80.0;
        if(_finite(shipY) && shipY+80.0>topY) topY=shipY+80.0;
        return (std::max)(240.0,(std::min)(4500.0,topY-anchorY));
    }

    // In Ogre 2.0 relative-origin rendering, dynRoot->mPosition is -relOrigin when
    // propagateRelativeOrigin=false (Kenshi default), or (0,0,0) when propagated.
    // Subtracting (relOrigin + dynRootPos) guarantees derived position is always
    // (anchorWorld - relOrigin) in both modes without double-subtraction.
    inline MovementControls::Vector WaypointLocalPosition(
        const MovementControls::Vector& anchorWorld,
        const MovementControls::Vector& relOrigin,
        const MovementControls::Vector& dynRootPos)
    {
        return anchorWorld - (relOrigin + dynRootPos);
    }

    inline std::wstring FormatDistance(double meters)
    {
        if(!_finite(meters) || meters<0.0) meters=0.0;
        std::wostringstream os;
        if(meters<1000.0) os<<static_cast<int>(meters+0.5)<<L"m";
        else os<<std::fixed<<std::setprecision(1)<<(meters/1000.0)<<L"km";
        return os.str();
    }
}
