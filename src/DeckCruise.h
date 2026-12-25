// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckDrive.h"
#include "DeckYaw.h"
#include <algorithm>

// Translation dynamics. Yaw will join the same transaction after the native
// collider and character direction transforms have been verified.
namespace DeckCruise
{
    using MovementControls::Vector;
    const double STEP=1.0/30.0,DEFAULT_SPEED=40.0,MAX_SPEED=80.0,MIN_SPEED=0.5;
    const double MAX_WAYPOINT=20000,MAX_MAP_ROUTE=1000000,REVERSE_SPEED=30.0;
    const double ACCELERATION=16.0,BRAKING=24.0,LIFT_SPEED=12.0,FAST_ALTITUDE_SPEED=48.0,TERRAIN_CLIMB_SPEED=48.0,LANDING_SPEED=50.0,LIFT_BRAKING=8.0,VERTICAL_ACCEL=60.0;
    inline double EffectiveAcceleration(double radius)
    {
        if(!_finite(radius) || radius<=120.0) return ACCELERATION;
        return (std::max)(10.0,ACCELERATION*std::sqrt(120.0/radius));
    }
    inline double EffectiveBraking(double radius)
    {
        if(!_finite(radius) || radius<=120.0) return BRAKING;
        return (std::max)(5.5,BRAKING*(120.0/radius));
    }
    const double MAX_FRAME_SIM=0.35,FRAME_CPU_SECONDS=0.018;
    const unsigned int MAX_SUBSTEPS=24;
    inline double Length(const Vector& p) { return std::sqrt(p.dot(p)); }
    inline Vector Approach(const Vector& from,const Vector& to,double change)
    {
        const Vector d=to-from;const double n=Length(d);
        return n<=change?to:from+d*(change/n);
    }
    inline bool Speed(double value) { return _finite(value) && value>=MIN_SPEED && value<=MAX_SPEED; }
    inline double SimulationMultiplier(double frame)
    {
        return _finite(frame) && frame>=0 && frame<=100?frame:-1;
    }
    inline bool Waypoint(const Vector& origin,const Vector& target,Vector& goal,Vector& direction,double& distance,bool mapRoute=false)
    {
        if(!origin.finite() || !target.finite()) return false;
        goal=Vector(target.x,origin.y,target.z);const Vector delta=goal-origin;
        distance=Length(delta);
        return _finite(distance) && distance>=0.01 && distance<=(mapRoute?MAX_MAP_ROUTE:MAX_WAYPOINT) && DeckDrive::Unit(delta,direction);
    }
    inline bool FlightPlanePoint(const Vector& origin,const Vector& direction,double altitude,Vector& point)
    {
        if(!origin.finite() || !direction.finite() || !_finite(altitude) || fabs(direction.y)<1e-6) return false;
        const double time=(altitude-origin.y)/direction.y;
        if(!_finite(time) || time<0 || time>MAX_WAYPOINT*4) return false;
        point=origin+direction*time;point.y=altitude;return point.finite();
    }
    // Signed shortest yaw angle (radians, positive rotates +Z toward +X matching DeckRigid::Transform)
    inline double HeadingError(const Vector& forward,const Vector& targetDirection)
    {
        const double fl=std::sqrt(forward.x*forward.x+forward.z*forward.z);
        const double tl=std::sqrt(targetDirection.x*targetDirection.x+targetDirection.z*targetDirection.z);
        if(!_finite(fl) || !_finite(tl) || fl<1e-9 || tl<1e-9) return 0;
        const double fx=forward.x/fl,fz=forward.z/fl;
        const double tx=targetDirection.x/tl,tz=targetDirection.z/tl;
        return std::atan2(fz*tx-fx*tz,fx*tx+fz*tz);
    }

    // Compare a curved bow approach with a stern approach once per new order.
    // The choice stays latched through terrain throttling and final corrections.
    inline bool PreferReverse(double angle,double range,double speed,double radius,double longitudinal,bool preferSternEscape=false)
    {
        const double pi=3.141592653589793;
        if(angle<=pi*0.5+0.04) return false;
        if(preferSternEscape && range<=1200.0) return true;
        if(range<=100.0) return true;
        if(radius>=300.0 && angle>=2.18 && range<=450.0) return true;
        const double rate=DeckYaw::MaxRate(fabs(longitudinal),radius);
        if(rate<=1e-9 || speed<=1e-9) return false;
        const double turnSaved=(2*angle-pi)/rate;
        const double travelCost=range*(1.0/(std::min)(speed,REVERSE_SPEED)-1.0/speed);
        return turnSaved>travelCost+longitudinal/EffectiveBraking(radius);
    }

    // Conservative combined translation/outer-yaw displacement below 0.7.
    // Accelerations are bounded over the entire next step, including reversal.
    // At low speed this stays at 30Hz; high speed splits only as necessary.
    inline double SafeStep(double speed,double angularSpeed,double radius)
    {
        if(!_finite(speed) || speed<0 || !_finite(angularSpeed) || !_finite(radius) || radius<0) return 0;
        const double bound=std::sqrt(speed*speed+LIFT_SPEED*LIFT_SPEED)+36*STEP+fabs(angularSpeed)*radius;
        return (std::min)(STEP,0.7/(std::max)(1.0,bound));
    }

    // A bow gunner can lose the scene ray on every long sweep even though
    // the smaller retry succeeds. Retain only a displacement limit. Never
    // reuse a hit, change the retry count or grant permission to move.
    class BowSweep
    {
        unsigned int voyage,step,index,serial,face,stable;
        double limit;
    public:
        BowSweep():voyage(0),step(0),index(0),serial(0),face(~0U),stable(0),limit(14.5) {}
        double span(unsigned int trip) const { return voyage==trip?limit:14.5; }
        void rolledBack(unsigned int trip,unsigned int shift,unsigned int person,
                        unsigned int identity,unsigned int key)
        {
            if(key==~0U) return;
            if(trip!=voyage) { *this=BowSweep();voyage=trip; }
            const bool same=face==key && index==person && serial==identity;
            // A second attempt at the same shift is still one incident.
            if((same && shift!=step && shift-step<=8) || limit<14.5)
                limit=(std::max)(.5,(std::min)(2.0,limit*.5));
            index=person;serial=identity;face=key;step=shift;stable=0;
        }
        void committed(unsigned int trip,unsigned int shift)
        {
            if(trip!=voyage || limit>=14.5 || shift==step) return;
            // Open the window gradually, only after full crew commits.
            if(++stable>=12) { limit=(std::min)(14.5,limit*1.5);stable=0; }
        }
    };

    // No catch-up debt after a stall or budget exhaustion. Bounds apply both
    // to simulated time and complete all-passenger transactions per frame.
    class Clock
    {
        double m_remainder,m_dropped;
        unsigned int m_steps;
        bool m_limited;
    public:
        BowSweep bow;
        Clock():m_remainder(0),m_dropped(0),m_steps(0),m_limited(false) {}
        void reset() { bow=BowSweep();m_remainder=m_dropped=0;m_steps=0;m_limited=false; }
        void begin(double realElapsed,double multiplier,bool paused)
        {
            m_steps=0;m_limited=false;
            if(paused) { m_remainder=0;return; }
            if(!_finite(realElapsed) || realElapsed<=0 || !_finite(multiplier) || multiplier<0 || multiplier>100) return;
            const double incoming=realElapsed*multiplier;
            if(!_finite(incoming)) return;
            const double total=m_remainder+incoming;
            m_remainder=(std::min)(MAX_FRAME_SIM,total);
            if(total>MAX_FRAME_SIM) { m_dropped+=total-MAX_FRAME_SIM;m_limited=true; }
        }
        void discard()
        { if(m_remainder>0) { m_dropped+=m_remainder;m_remainder=0;m_limited=true; } }
        void clampRemainder(double maxKeep)
        {
            const double limit=(maxKeep>0 && _finite(maxKeep))?maxKeep:0.0;
            if(m_remainder>limit) { m_dropped+=m_remainder-limit;m_remainder=limit;m_limited=true; }
        }
        bool take(double step=STEP)
        {
            if(!_finite(step) || step<=0 || step>STEP+1e-10) return false;
            if(m_remainder+1e-10<step) return false;
            if(m_steps>=MAX_SUBSTEPS) { discard();return false; }
            m_remainder=(std::max)(0.0,m_remainder-step);++m_steps;return true;
        }
        // Reserve one interval for a single swept world transaction. Integrate
        // steering at SafeStep resolution inside the interval, without rebuilding
        // the room, character and physics snapshots for each integration slice.
        double takeFlight(double speed,double yawRate,double radius,bool steering,double verticalRate=0.0,unsigned int retries=0,unsigned int trip=0)
        {
            if(m_remainder<0.001 || !_finite(speed) || speed<0 || !_finite(radius) || radius<0 || !_finite(yawRate)) return 0;
            if(m_steps>=MAX_SUBSTEPS) { discard();return 0; }
            const double horizon=0.22;
            const double vRate=(verticalRate>0.0 && _finite(verticalRate))?verticalRate:0.0;
            const double angular=steering?(std::max)(fabs(yawRate),DeckYaw::MaxRate(speed,radius))+DeckYaw::EffectiveAccel(radius)*horizon:0;
            const double rate=(std::max)(1.0,sqrt(speed*speed+vRate*vRate)+ACCELERATION*horizon+angular*radius);
            // A repeated scene miss near a turning bow is often caused by
            // testing the same large step against an older broad phase.
            // Subdivide only after rollback. Reserve unused time for the
            // next validated substep under the normal per-frame budget.
            const double span=(std::min)(bow.span(trip),retries==0?14.5:(retries==1?2.0:.5));
            const double dt=(std::min)(m_remainder,(std::min)(horizon,span/rate));
            m_remainder-=dt;++m_steps;return dt;
        }
        bool limited() const { return m_limited; }
        double dropped() const { return m_dropped; }
    };

    enum RegionState { RegionReady, InvalidBounds, OutsideMap, RequestLimit, ZonePending,
                       StreamUnavailable, GridPending, GroundPending };
    inline const char* RegionReason(RegionState state)
    {
        switch(state)
        {
            case RegionReady:return "ready";
            case InvalidBounds:return "bounds";
            case OutsideMap:return "outside_map";
            case RequestLimit:return "limit";
            case ZonePending:return "zone";
            case StreamUnavailable:return "stream";
            case GridPending:return "grid";
            case GroundPending:return "ground";
            default:return "unknown";
        }
    }
    inline bool CanWait(RegionState state)
    { return state==ZonePending || state==GridPending || state==GroundPending; }

    class Controller
    {
        DeckDrive::Mode m_mode;
        bool m_braking,m_altitude,m_smoothVertical;
        int m_gear;
        double m_altitudeGoal,m_verticalLimit;
        Vector m_position,m_goal,m_direction,m_velocity;
        double m_speed,m_distance,m_travelled;
        bool m_evading;
        double m_riseUsed,m_holdDistance;
        Vector m_lastClimb;
        Vector m_corridor;
        double m_corridorRadius;
        void resetRouteGuards() { m_corridorRadius=0;m_evading=false;m_riseUsed=m_holdDistance=0; }
        double sinceClimb(const Vector& p) const
        { return Length(Vector(p.x-m_lastClimb.x,0,p.z-m_lastClimb.z)); }
    public:
        Controller():m_mode(DeckDrive::STOPPED),m_braking(false),m_altitude(false),m_smoothVertical(false),m_gear(0),m_altitudeGoal(0),m_verticalLimit(LIFT_SPEED),m_speed(DEFAULT_SPEED),m_distance(0),m_travelled(0) { resetRouteGuards(); }
        DeckDrive::Mode mode() const { return m_mode; }
        bool active() const { return m_mode!=DeckDrive::STOPPED || m_altitude; }
        bool continuous() const { return m_mode==DeckDrive::MANUAL && !m_braking; }
        bool braking() const { return m_braking; }
        bool reversing() const { return m_mode==DeckDrive::DESTINATION && m_gear<0; }
        int gear() const { return m_gear; }
        void forceReverse(bool enable) { m_gear=enable?-1:0; }
        double routeSpeed() const { return reversing()?(std::min)(m_speed,REVERSE_SPEED):m_speed; }
        double speed() const { return m_speed; }
        double actualSpeed() const { return Length(m_velocity); }
        double horizontalSpeed() const { return std::sqrt(m_velocity.x*m_velocity.x+m_velocity.z*m_velocity.z); }
        double verticalSpeed() const { return m_velocity.y; }
        double distance() const { return m_distance; }
        double travelled() const { return m_travelled; }
        const Vector& goal() const { return m_goal; }
        const Vector& direction() const { return m_direction; }
        const Vector& velocity() const { return m_velocity; }
        double remaining() const { return continuous() || m_braking?0:Length(m_goal-m_position); }
        bool evading() const { return m_evading; }
        // Retain the original forecast footprint even after velocity goes to zero.
        // There is no second queued command to resurrect after a stop or retarget.
        bool waitingForRegion() const { return m_corridorRadius>0; }
        const Vector& corridor() const { return m_corridor; }
        double corridorRadius() const { return m_corridorRadius; }
        bool waitForRegion(RegionState state,const Vector& center,double radius)
        {
            if(!CanWait(state) || m_mode!=DeckDrive::DESTINATION || m_braking || m_evading ||
               !center.finite() || !_finite(radius) || radius<=0) return false;
            m_velocity=Vector();m_corridor=center;m_corridorRadius=radius;
            return true;
        }
        bool releaseRegion(RegionState state)
        {
            if(!waitingForRegion() || state!=RegionReady) return false;
            m_corridorRadius=0;return true;
        }
        bool holdClearance() const
        { return m_mode==DeckDrive::DESTINATION && (m_evading || (m_holdDistance>0 && sinceClimb(m_position)<m_holdDistance)); }
        // Drop the uncommitted step but keep the horizontal destination.
        bool escape(const Vector& origin,double rise,double hold)
        {
            if(m_mode!=DeckDrive::DESTINATION || m_evading || m_braking || !origin.finite() ||
                !_finite(rise) || rise<=0 || rise>480 || !_finite(hold) || hold<=0) return false;
            const double used=sinceClimb(origin)>=360?0:m_riseUsed;
            const double rate=rise>48.0?TERRAIN_CLIMB_SPEED:LIFT_SPEED;
            if(used+rise>960 || !setAltitude(origin,origin.y+rise,rate,false,false,rise>48.0)) return false;
            m_lastClimb=origin;m_holdDistance=hold;m_riseUsed=used+rise;
            m_evading=true;m_velocity=Vector();return true;
        }
        void liftOnly(double dt,Vector& next)
        {
            const double rate=(m_verticalLimit>0.0)?m_verticalLimit:LIFT_SPEED;
            const double dy=(std::min)(m_altitudeGoal-m_position.y,rate*dt);
            m_position.y+=dy;m_travelled+=dy;next=m_position;
            if(m_position.y>=m_altitudeGoal-1e-7) { m_evading=m_altitude=false;m_velocity=Vector(); }
            else m_velocity=Vector(0,rate,0);
        }
        void stop() { resetRouteGuards();m_altitude=false;m_mode=DeckDrive::STOPPED;m_braking=false;m_velocity=Vector(); }
        void brake()
        {
            resetRouteGuards();
            m_velocity.y=0;
            if(!active()) return;
            m_altitude=false;m_braking=true;m_mode=DeckDrive::MANUAL;m_direction=Vector();
        }
        bool altitudeActive() const { return m_altitude; }
        double verticalStep(double error,double dt) const
        {
            const double fixedRate=m_verticalLimit>LIFT_SPEED?(std::min)(m_verticalLimit,sqrt(36+18*fabs(error))):m_verticalLimit;
            if(!m_smoothVertical) return dt*fixedRate;
            const double desiredMag=(std::min)(m_verticalLimit,sqrt(36.0+36.0*fabs(error)));
            const double target=(error<0?-desiredMag:desiredMag);
            const double cur=m_velocity.y;
            const double maxDelta=VERTICAL_ACCEL*dt;
            double nextRate=cur;
            if(target>cur) nextRate=(std::min)(target,cur+maxDelta);
            else if(target<cur) nextRate=(std::max)(target,cur-maxDelta);
            if((error>0 && nextRate<=0) || (error<0 && nextRate>=0))
                nextRate=(error>0?1.0:-1.0)*(std::min)(desiredMag,maxDelta);
            return dt*fabs(nextRate);
        }
        double altitudeGoal() const { return m_altitudeGoal; }
        void cancelAltitude() { m_evading=false;m_smoothVertical=false;m_velocity.y=0;if(m_altitude && m_mode==DeckDrive::STOPPED) { m_mode=DeckDrive::MANUAL;m_direction=Vector();m_braking=true; }m_altitude=false; }
        bool setAltitude(const Vector& origin,double worldY,double limit,bool only,bool landing=false,bool terrainClimb=false)
        {
            const double maxAllowed=((landing && only && worldY<origin.y)?LANDING_SPEED:(terrainClimb?FAST_ALTITUDE_SPEED:LIFT_SPEED));
            if(!origin.finite() || !_finite(worldY) || fabs(worldY)>100000 || !_finite(limit) || limit<=0 || limit>maxAllowed) return false;
            if(active()) reconcile(origin);else m_position=origin;
            m_altitudeGoal=worldY;m_verticalLimit=limit;m_altitude=true;m_smoothVertical=terrainClimb;m_braking=false;
            if(only) { resetRouteGuards();m_mode=DeckDrive::STOPPED;m_direction=Vector(); }
            if(m_mode==DeckDrive::DESTINATION) m_goal.y=worldY;
            return true;
        }
        bool setSpeed(double value) { if(!Speed(value)) return false;m_speed=value;return true; }
        void reconcile(const Vector& actual)
        {
            // Keep the double position exactly while the host displays its
            // last rounded projection. Any native edit takes over all axes.
            if(!active() || static_cast<float>(m_position.x)!=actual.x ||
               static_cast<float>(m_position.y)!=actual.y || static_cast<float>(m_position.z)!=actual.z)
                m_position=actual;
        }
        void retargetDirection(const Vector& axis)
        { Vector unit;if(continuous() && DeckDrive::Unit(axis,unit)) m_direction=unit; }
        bool start(DeckDrive::Mode mode,const Vector& origin,const Vector& axis,const Vector& target,double speed,double distance,bool mapRoute=false)
        {
            if(!Speed(speed)) return false;
            Vector goal,direction;
            if(mode==DeckDrive::DESTINATION)
            { if(!Waypoint(origin,target,goal,direction,distance,mapRoute)) return false; }
            else
            {
                // Preserve the old finite debug movement limit independently.
                DeckDrive::Controller route;
                if(!route.start(mode,origin,axis,target,1,distance)) return false;
                goal=route.goal();direction=route.direction();distance=route.distance();
            }
            const bool retain=active() && Length(origin-m_position)<0.1;
            if(!retain) m_velocity=Vector();
            if(retain) reconcile(origin);else m_position=origin;
            resetRouteGuards();m_gear=0;m_mode=mode;m_braking=false;m_goal=goal;m_direction=direction;
            m_speed=speed;m_distance=distance;m_travelled=0;return true;
        }
        // Direct driving supplies bounded world velocity; vertical and forward
        // controls stay independent instead of normalizing a diagonal axis.
        void manualVelocity(const Vector& origin,const Vector& wanted)
        {
            if(!origin.finite() || !wanted.finite()) return;
            if(!active()) m_velocity=Vector();
            if(m_evading) cancelAltitude();
            reconcile(origin);
            resetRouteGuards();m_mode=DeckDrive::MANUAL;m_braking=false;
            m_direction=wanted*(1.0/m_speed);
        }
        bool tick(double dt,bool paused,Vector& next,double radius=0.0)
        {
            if(!active() || waitingForRegion() || paused || !_finite(dt) || dt<=0) return false;
            if(dt>STEP) dt=STEP;
            const double accel=EffectiveAcceleration(radius),decel=EffectiveBraking(radius);
            Vector desired;
            if(m_altitude && m_mode==DeckDrive::DESTINATION) m_goal.y=m_altitudeGoal;
            if(!m_braking)
            {
                if(m_mode==DeckDrive::MANUAL) desired=m_direction*m_speed;
                else if(m_mode!=DeckDrive::STOPPED)
                {
                    Vector error=m_goal-m_position;
                    // A navigation waypoint is horizontal. Arrival must not
                    // cancel a still-running independent height adjustment.
                    if(m_mode==DeckDrive::DESTINATION) error.y=0;
                    const double remaining=Length(error);
                    if(remaining<=0.025 && horizontalSpeed()<=0.15 &&
                        (m_mode==DeckDrive::DESTINATION || fabs(error.y)<0.025))
                    {
                        m_travelled+=remaining;m_position.x=m_goal.x;m_position.z=m_goal.z;
                        if(m_mode==DeckDrive::DISTANCE) m_position.y=m_goal.y;
                        m_mode=DeckDrive::STOPPED;m_velocity.x=m_velocity.z=0;
                    }
                    else
                    {
                        double wanted=(std::min)(m_speed,(std::min)(remaining*1.8,std::sqrt(1.4*decel*remaining)));
                        if(remaining>1e-12) desired=error*(wanted/remaining);
                    }
                }
            }
            const Vector old=m_velocity;
            const Vector oldHorizontal(old.x,0,old.z),desiredHorizontal(desired.x,0,desired.z);
            const bool slowing=m_braking || oldHorizontal.dot(desiredHorizontal)<0 || Length(desiredHorizontal)<Length(oldHorizontal);
            // Extra thrust when downshifting at speed. Keep the conservative
            // lower deceleration for arrival and collision lookahead.
            const double brakeRate=(std::max)(decel,(std::min)(BRAKING,horizontalSpeed()*0.24));
            const Vector horizontal=Approach(oldHorizontal,desiredHorizontal,(slowing?brakeRate:accel)*dt);
            double vertical=0;
            if(m_altitude)
            {
                const double error=m_altitudeGoal-m_position.y;
                vertical=(error<0?-1:1)*(std::min)(verticalStep(error,dt),fabs(error));
                if(fabs(error)<=verticalStep(error,dt)+1e-10) m_altitude=false;
            }
            else if(!m_braking && fabs(desired.y)>1e-9)
            {
                vertical=(desired.y<0?-1:1)*LIFT_SPEED*dt;
                if(m_mode==DeckDrive::DISTANCE && fabs(vertical)>fabs(m_goal.y-m_position.y)) vertical=m_goal.y-m_position.y;
            }
            // Lift is a fixed-rate channel, independent of horizontal inertia.
            // The last short step lands exactly on its goal without overshoot.
            m_velocity=Vector(horizontal.x,vertical/dt,horizontal.z);
            const Vector displacement((old.x+horizontal.x)*(dt*0.5),vertical,(old.z+horizontal.z)*(dt*0.5));
            m_position=m_position+displacement;m_travelled+=Length(displacement);next=m_position;
            if(!m_altitude && m_mode==DeckDrive::STOPPED) m_velocity.y=0;
            if((m_braking || (m_mode==DeckDrive::STOPPED && !m_altitude)) && horizontalSpeed()<0.001) stop();
            return true;
        }
        bool tickWithHeading(double dt,bool paused,const Vector& forward,bool canYaw,Vector& next,double& headingError,double radius=0.0)
        {
            headingError=0;
            if(m_mode!=DeckDrive::DESTINATION || m_braking || !canYaw) return tick(dt,paused,next,radius);
            if(!active() || waitingForRegion() || paused || !_finite(dt) || dt<=0) return false;
            if(dt>STEP) dt=STEP;
            const double accel=EffectiveAcceleration(radius),decel=EffectiveBraking(radius);
            Vector desired;
            if(m_altitude) m_goal.y=m_altitudeGoal;
            Vector error=m_goal-m_position;
            error.y=0;
            const double remaining=Length(error);
            if(remaining<=0.08 && horizontalSpeed()<=0.20)
            {
                m_travelled+=remaining;m_position.x=m_goal.x;m_position.z=m_goal.z;
                m_mode=DeckDrive::STOPPED;m_velocity.x=m_velocity.z=0;headingError=0;
            }
            else if(remaining>1e-12)
            {
                const Vector toTarget=error*(1.0/remaining);
                const double fl=std::sqrt(forward.x*forward.x+forward.z*forward.z);
                Vector axis;
                if(fl>=1e-9 && forward.finite())
                {
                    axis=Vector(forward.x/fl,0,forward.z/fl);
                    if(!m_gear) m_gear=PreferReverse(fabs(HeadingError(axis,toTarget)),remaining,m_speed,radius,axis.dot(m_velocity))?-1:1;
                    axis=axis*m_gear;
                }
                const double wanted=(std::min)(routeSpeed(),(std::min)(remaining*1.8,std::sqrt(1.4*decel*remaining)));
                if(fl<1e-9 || !forward.finite())
                {
                    desired=toTarget*wanted;
                }
                else if(remaining<=4.0)
                {
                    headingError=0;
                    desired=toTarget*wanted;
                }
                else
                {
                    const Vector bow=axis;
                    const double angleErr=HeadingError(bow,toTarget);
                    const double absErr=fabs(angleErr);
                    headingError=angleErr;
                    if(absErr<=0.20)
                    {
                        desired=toTarget*wanted;
                    }
                    else
                    {
                        const double sp=horizontalSpeed();
                        const double maxYaw=DeckYaw::MaxRate(sp,radius);
                        const double sinFactor=(absErr>=1.5707963268)?1.0:(std::max)(0.20,std::sin(absErr));
                        const double curveCap=remaining*maxYaw/(2.1*sinFactor);
                        double angFactor=0.45+0.55*(std::max)(0.0,std::cos(absErr));
                        if(absErr>2.6 && remaining<100.0) angFactor=0.12;
                        const double curvedSpeed=(std::min)(wanted*angFactor,curveCap);
                        // Near the dock aim part of the thrust along the approach.
                        // This prevents an oblique reverse from spiralling around the goal.
                        const double docking=(std::min)(1.0,(std::max)(0.0,(140.0-remaining)/40.0));
                        const double assist=docking*0.72+(1.0-docking)*(m_gear<0?0.45:0.0);
                        desired=(bow*(1.0-assist)+toTarget*assist)*curvedSpeed;
                    }
                }
            }
            const Vector old=m_velocity;
            const Vector oldHorizontal(old.x,0,old.z),desiredHorizontal(desired.x,0,desired.z);
            const bool slowing=m_braking || oldHorizontal.dot(desiredHorizontal)<0 || Length(desiredHorizontal)<Length(oldHorizontal);
            // Extra thrust when downshifting at speed. Keep the conservative
            // lower deceleration for arrival and collision lookahead.
            const double brakeRate=(std::max)(decel,(std::min)(BRAKING,horizontalSpeed()*0.24));
            const Vector horizontal=Approach(oldHorizontal,desiredHorizontal,(slowing?brakeRate:accel)*dt);
            double vertical=0;
            if(m_altitude)
            {
                const double verror=m_altitudeGoal-m_position.y;
                vertical=(verror<0?-1:1)*(std::min)(verticalStep(verror,dt),fabs(verror));
                if(fabs(verror)<=verticalStep(verror,dt)+1e-10) m_altitude=false;
            }
            m_velocity=Vector(horizontal.x,vertical/dt,horizontal.z);
            const Vector displacement((old.x+horizontal.x)*(dt*0.5),vertical,(old.z+horizontal.z)*(dt*0.5));
            m_position=m_position+displacement;m_travelled+=Length(displacement);next=m_position;
            if(!m_altitude && m_mode==DeckDrive::STOPPED) m_velocity.y=0;
            if(m_mode==DeckDrive::STOPPED && !m_altitude && horizontalSpeed()<0.001) stop();
            return true;
        }
    };

    // Only the final rigid transform is submitted. The world travels along
    // that segment and yaw arc, both covered by the full swept envelope.
    inline bool Integrate(Controller& ship,DeckYaw::Controller& steer,double seconds,
        const Vector& origin,Vector forward,bool waypointTurn,double radius,
        Vector& next,double& yaw,unsigned int& slices)
    {
        next=origin;yaw=0;slices=0;
        if(ship.waitingForRegion()) return false;
        if(!_finite(seconds) || seconds<=0 || seconds>0.221 || !origin.finite() || !forward.finite()) return false;
        while(seconds>1e-9 && (ship.active() || steer.active()))
        {
            const double usedEnvelope=Length(next-origin)+radius*fabs(yaw);
            if(usedEnvelope>=14.8) break;
            // A pure lift with neutral helm cannot rotate. Reserving a full
            // hover turn here exhausted 64 slices on large hulls while the
            // outer clock correctly reserved only vertical travel.
            const bool liftOnly=ship.mode()==DeckDrive::STOPPED && ship.altitudeActive() &&
                ship.horizontalSpeed()==0 && !steer.active() && steer.rate()==0;
            const double angular=liftOnly?0:(std::max)(fabs(steer.rate()),DeckYaw::MaxRate(ship.horizontalSpeed(),radius));
            const double dt=(std::min)(seconds,SafeStep(ship.actualSpeed(),angular,radius));
            if(dt<=0 || ++slices>64) return false;
            const double stepBound=(ship.actualSpeed()+angular*radius+2.0)*dt;
            if(slices>1 && usedEnvelope+stepBound>15.2) break;
            if(ship.evading())
            {
                steer.stop();ship.liftOnly(dt,next);
                // Give forward motion its own swept test after the climb.
                if(!ship.evading()) break;
                seconds-=dt;continue;
            }
            Vector before=next;double error=0;
            const bool turn=waypointTurn && ship.mode()==DeckDrive::DESTINATION && !ship.braking();
            if(turn) ship.tickWithHeading(dt,false,forward,true,next,error,radius);
            else ship.tick(dt,false,next,radius);
            const double motion=Length(next-before);
            const double angle=turn?steer.tickToward(error,dt,ship.horizontalSpeed(),radius,motion):
                steer.tick(dt,ship.horizontalSpeed(),radius,motion);
            const double c=cos(angle),s=sin(angle);
            forward=Vector(c*forward.x+s*forward.z,0,-s*forward.x+c*forward.z);
            yaw+=angle;seconds-=dt;
        }
        return slices && next.finite() && _finite(yaw) && fabs(yaw)<=0.10 &&
            Length(next-origin)+radius*fabs(yaw)<=16.0;
    }
}
