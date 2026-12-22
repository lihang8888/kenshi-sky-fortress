// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckTranslation.h"
#include <algorithm>
#include <deque>

namespace DeckRigid
{
    using MovementControls::Vector;
    struct Transform
    {
        Vector before,after;
        double angle,c,s;
        Transform(const Vector& a=Vector(),const Vector& b=Vector(),double yaw=0)
            :before(a),after(b),angle(yaw),c(std::cos(yaw)),s(std::sin(yaw))
        { if(!a.finite() || !b.finite() || !_finite(yaw)) throw std::runtime_error("nonfinite rigid deck transform"); }
        Vector direction(const Vector& p) const { return Vector(c*p.x+s*p.z,p.y,-s*p.x+c*p.z); }
        Vector point(const Vector& p) const { return after+direction(p-before); }
        Transform inverse() const { return Transform(after,before,-angle); }
        void raw(void* address,bool position,double units=1) const
        {
            float f[3];std::memcpy(f,address,sizeof(f));Vector p(f[0],f[1],f[2]);
            p=position?(point(p*(1/units))*units):direction(p);
            f[0]=static_cast<float>(p.x);f[1]=static_cast<float>(p.y);f[2]=static_cast<float>(p.z);
            std::memcpy(address,f,sizeof(f)); // Fourth float can be native metadata.
        }
        double bound(double radius) const
        {
            const Vector d=after-before;
            return std::sqrt(d.dot(d))+2*radius*std::fabs(std::sin(angle*0.5));
        }
    };
    template<class Array> void Edges(Array& a,const Transform& t)
    { for(int i=0;i<a.m_size;++i) { t.raw(&a.m_data[i].mLeft,true,0.1);t.raw(&a.m_data[i].mRight,true,0.1); } }
    template<class H> void Character(H& h,const Transform& t)
    {
        if(!DeckTranslation::Ready(h)) throw std::runtime_error("rigid character arrays rejected before mutation");
        t.raw(&h.position,true,0.1);t.raw(&h.goal,true,0.1);t.raw(&h.boundaryPos,true,0.1);
        t.raw(&h.velocity,false);t.raw(&h.waypointDirection,false);t.raw(&h.directionMoved,false);
        Edges(h.currentPath,t);Edges(h.boundary,t);
        t.raw(&h.cachedEdge.mLeft,true,0.1);t.raw(&h.cachedEdge.mRight,true,0.1);t.raw(&h.edgeCache.centre,true,0.1);
        for(int i=0;i<h.edgeCache.edges.m_size;++i) { t.raw(&h.edgeCache.edges.m_data[i].a,true,0.1);t.raw(&h.edgeCache.edges.m_data[i].b,true,0.1); }
    }
    template<class Filter> bool PairedHistory(const Filter& x,const Filter& z)
    { return x.isPositionsFilter==z.isPositionsFilter && x.mHistoryBufferX.size()==z.mHistoryBufferX.size() && x.mHistoryBufferX.size()<=256; }
    template<class Filter> void History(Filter& x,Filter& z,const Transform& t)
    {
        if(!PairedHistory(x,z)) throw std::runtime_error("rigid movement histories are not paired");
        std::deque<float>::iterator a=x.mHistoryBufferX.begin(),b=z.mHistoryBufferX.begin();
        for(;a!=x.mHistoryBufferX.end();++a,++b)
        { const Vector p(*a,0,*b);const Vector q=x.isPositionsFilter?t.point(p):t.direction(p);*a=static_cast<float>(q.x);*b=static_cast<float>(q.z); }
    }
    struct Matrix
    {
        float value[9];
        bool valid() const
        {
            for(int i=0;i<9;++i) if(!_finite(value[i])) return false;
            const Vector x(value[0],value[3],value[6]),y(value[1],value[4],value[7]),z(value[2],value[5],value[8]);
            const double det=x.x*(y.y*z.z-y.z*z.y)-y.x*(x.y*z.z-x.z*z.y)+z.x*(x.y*y.z-x.z*y.y);
            return fabs(x.dot(x)-1)<0.01 && fabs(y.dot(y)-1)<0.01 && fabs(z.dot(z)-1)<0.01 &&
                fabs(x.dot(y))<0.01 && fabs(x.dot(z))<0.01 && fabs(y.dot(z))<0.01 && fabs(det-1)<0.02;
        }
        Matrix orthonormalized() const
        {
            if(!valid()) return *this;
            Vector x(value[0],value[3],value[6]),y(value[1],value[4],value[7]);
            const double lx=sqrt(x.dot(x));
            if(!(lx>0)) return *this;
            x=x*(1.0/lx);
            y=y-x*x.dot(y);
            const double ly=sqrt(y.dot(y));
            if(!(ly>0)) return *this;
            y=y*(1.0/ly);
            const Vector z(x.y*y.z-x.z*y.y,x.z*y.x-x.x*y.z,x.x*y.y-x.y*y.x);
            Matrix out;
            out.value[0]=static_cast<float>(x.x); out.value[3]=static_cast<float>(x.y); out.value[6]=static_cast<float>(x.z);
            out.value[1]=static_cast<float>(y.x); out.value[4]=static_cast<float>(y.y); out.value[7]=static_cast<float>(y.z);
            out.value[2]=static_cast<float>(z.x); out.value[5]=static_cast<float>(z.y); out.value[8]=static_cast<float>(z.z);
            return out;
        }
        Matrix rotated(const Transform& t) const
        {
            Matrix out;
            for(int column=0;column<3;++column)
            { const Vector p=t.direction(Vector(value[column],value[3+column],value[6+column]));
              out.value[column]=static_cast<float>(p.x);out.value[3+column]=static_cast<float>(p.y);out.value[6+column]=static_cast<float>(p.z); }
            return out.orthonormalized();
        }
        bool matches(const Matrix& other) const
        { double n=0;for(int i=0;i<9;++i) { const double d=value[i]-other.value[i];n+=d*d; }return n<0.0001; }
    };
    // SDK implementation lives in the one TU that includes PhysX headers.
    void SetActorPose(void* actor,const Matrix& rotation,const Vector& position);
}
