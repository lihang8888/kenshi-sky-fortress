// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "MovementControls.h"
#include <vector>
#include <limits>
#include <algorithm>

namespace VehicleGround
{
    using MovementControls::Vector;
    const unsigned int SIDE=9,SAMPLES=SIDE*SIDE,PER_FRAME=9;
    enum Status { EMPTY,SAMPLING,INCOMPLETE,WATER,ROUGH,TERRAIN_ONLY };
    struct Sample
    {
        Vector position;double ground;bool loaded,valid,water;
        Sample():ground(0),loaded(false),valid(false),water(false) {}
    };
    struct Report
    {
        Status status;unsigned int checked,valid,wet;
        double rootHeight,bottomOffset,minimum,maximum,clearance,suggestedRoot,descent,maxGap;
        Report():status(EMPTY),checked(0),valid(0),wet(0),rootHeight(0),bottomOffset(0),minimum(0),maximum(0),clearance(0),suggestedRoot(0),descent(0),maxGap(0) {}
        bool complete() const { return checked==SAMPLES && valid==SAMPLES; }
    };
    // This is explicitly an AABB terrain estimate. It does not certify hull
    // contact, obstacle clearance, ramp connectivity or permission to descend.
    class Survey
    {
        Vector m_root,m_center,m_half;
        Report m_report;
        std::vector<Sample> m_samples;
    public:
        Survey():m_samples(SAMPLES) {}
        void clear() { m_report=Report(); }
        const Report& report() const { return m_report; }
        const Sample& sample(unsigned int i) const { return m_samples[i]; }
        bool start(const Vector& root,const Vector& center,const Vector& half)
        {
            if(!root.finite() || !center.finite() || !half.finite() || half.x<=0 || half.z<=0 || half.y<0 ||
                half.x>4096 || half.y>4096 || half.z>4096) return false;
            m_root=root;m_center=center;m_half=half;m_report=Report();m_report.status=SAMPLING;
            m_report.rootHeight=root.y;m_report.bottomOffset=center.y-half.y-root.y;
            m_report.maxGap=2*(std::max)(half.x,half.z)/(SIDE-1);
            for(unsigned int i=0;i<SAMPLES;++i)
            {
                m_samples[i]=Sample();
                m_samples[i].position=Vector(center.x-half.x+2*half.x*(i%SIDE)/(SIDE-1),0,
                    center.z-half.z+2*half.z*(i/SIDE)/(SIDE-1));
            }
            return true;
        }
        bool matches(const Vector& root,const Vector& center,const Vector& half) const
        {
            const Vector a=root-m_root,b=center-m_center,c=half-m_half;
            return m_report.status!=EMPTY && root.finite() && center.finite() && half.finite() &&
                a.dot(a)<0.0001 && b.dot(b)<0.0001 && c.dot(c)<0.0001;
        }
        bool pending() const { return m_report.status==SAMPLING; }
        unsigned int next() const { return m_report.checked; }
        void add(bool loaded,bool valid,double ground,bool water)
        {
            if(!pending() || m_report.checked>=SAMPLES) return;
            Sample& s=m_samples[m_report.checked++];s.loaded=loaded;s.valid=loaded && valid && _finite(ground) && ground>-100000 && ground<100000;
            s.ground=ground;s.water=s.valid && water;
            if(s.valid)
            {
                if(!m_report.valid) m_report.minimum=m_report.maximum=ground;
                else { m_report.minimum=(std::min)(m_report.minimum,ground);m_report.maximum=(std::max)(m_report.maximum,ground); }
                ++m_report.valid;if(s.water) ++m_report.wet;
            }
            if(m_report.checked==SAMPLES)
            {
                if(!m_report.complete()) m_report.status=INCOMPLETE;
                else
                {
                    m_report.clearance=m_root.y+m_report.bottomOffset-m_report.maximum;
                    m_report.suggestedRoot=m_report.maximum-m_report.bottomOffset+0.5;
                    m_report.descent=m_root.y-m_report.suggestedRoot;
                    // Five world units is a provisional terrain screening band,
                    // not a landing tolerance. Large sampling gaps also fail.
                    m_report.status=m_report.wet?WATER:
                        (m_report.maximum-m_report.minimum>5 || m_report.maxGap>20?ROUGH:TERRAIN_ONLY);
                }
            }
        }
    };
}
