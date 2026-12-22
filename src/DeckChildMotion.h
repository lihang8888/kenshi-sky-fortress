// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "DeckRigid.h"
#include "DeckLocalMotion.h"
#include "DeckOrientation.h"
#include <cfloat>
#include <cstring>
#include <stdexcept>

// Pure offline-testable helpers for deck child doors and elevated target projection.
namespace DeckChildMotion
{
    struct DoorHullPoints
    {
        void* hull;
        unsigned char before[24];
        DoorHullPoints() : hull(NULL)
        {
            std::memset(before, 0, sizeof(before));
        }
        void capture(void* h)
        {
            if(!h) throw std::runtime_error("door hull pointer unavailable");
            hull = h;
            std::memcpy(before, static_cast<const char*>(h) + 0x74, 24);
            float fields[6];
            std::memcpy(fields, before, 24);
            for(int i = 0; i < 6; ++i)
            {
                if(!_finite(fields[i]))
                    throw std::runtime_error("nonfinite captured door queued position");
            }
        }
        void apply(const DeckRigid::Transform& transform) const
        {
            if(!hull) throw std::runtime_error("door hull pointer unavailable");
            unsigned char after[24];
            std::memcpy(after, before, 24);
            transform.raw(after, true);
            transform.raw(after + 12, true);
            float fields[6];
            std::memcpy(fields, after, 24);
            for(int i = 0; i < 6; ++i)
            {
                if(!_finite(fields[i]))
                    throw std::runtime_error("nonfinite door queued position");
            }
            std::memcpy(static_cast<char*>(hull) + 0x74, after, 24);
        }
        void translate(const MovementControls::Vector& delta) const
        {
            apply(DeckRigid::Transform(MovementControls::Vector(), delta));
        }
        void restore() const
        {
            if(!hull) throw std::runtime_error("door hull pointer unavailable");
            std::memcpy(static_cast<char*>(hull) + 0x74, before, 24);
        }
    };

    struct DoorCacheState
    {
        unsigned char anchor[48];
        unsigned char axes[24];
        bool forward;
        DoorCacheState() : forward(false)
        {
            std::memset(anchor, 0, sizeof(anchor));
            std::memset(axes, 0, sizeof(axes));
        }
    };

    inline void CaptureDoorCache(const void* building, DoorCacheState& out)
    {
        if(!building) throw std::runtime_error("door building pointer unavailable");
        const char* b = static_cast<const char*>(building);
        std::memcpy(out.anchor, b + 0x3A4, 48);
        std::memcpy(out.axes, b + 0x3D4, 24);
        float comesOut = 0.0f;
        std::memcpy(&comesOut, b + 0x394, 4);
        if(!_finite(comesOut)) throw std::runtime_error("nonfinite door opening geometry");
        out.forward = (comesOut != 0.0f);
        float f[18];
        std::memcpy(f, out.anchor, 48);
        std::memcpy(f + 12, out.axes, 24);
        const int count = out.forward ? 18 : 15;
        for(int i = 0; i < count; ++i)
        {
            if(!_finite(f[i]))
                throw std::runtime_error("nonfinite door opening anchor/axes");
        }
    }

    inline void ApplyDoorCache(void* building, const DoorCacheState& state, const DeckRigid::Transform& t)
    {
        if(!building) throw std::runtime_error("door building pointer unavailable");
        unsigned char a[48], v[24];
        std::memcpy(a, state.anchor, 48);
        std::memcpy(v, state.axes, 24);
        for(int i = 0; i < 4; ++i) t.raw(a + i * 12, true);
        t.raw(v, false);
        if(state.forward) t.raw(v + 12, false);
        char* b = static_cast<char*>(building);
        std::memcpy(b + 0x3A4, a, 48);
        std::memcpy(b + 0x3D4, v, 24);
    }

    inline void RestoreDoorCache(void* building, const DoorCacheState& state)
    {
        if(!building) throw std::runtime_error("door building pointer unavailable");
        char* b = static_cast<char*>(building);
        std::memcpy(b + 0x3A4, state.anchor, 48);
        std::memcpy(b + 0x3D4, state.axes, 24);
    }

    inline void TranslateDoorCache(void* building, const DoorCacheState& state, const MovementControls::Vector& delta)
    {
        ApplyDoorCache(building, state, DeckRigid::Transform(MovementControls::Vector(), delta));
    }

    struct UsageNodeState
    {
        void* node;
        // The native AI reads the LocationNode pose. The OBB alone only
        // moves the selection volume, leaving the approach goal behind.
        float position[3],orientation[4];
        unsigned char center[12];
        unsigned char rotation[36];
        UsageNodeState() : node(NULL)
        {
            std::memset(center, 0, sizeof(center));
            std::memset(rotation, 0, sizeof(rotation));
        }
    };

    inline bool CaptureUsageNode(void* node, UsageNodeState& out)
    {
        if(!node) return false;
        const char* p = static_cast<const char*>(node);
        float c[3], r[9];
        std::memcpy(out.position,p+0x48,12);
        std::memcpy(out.orientation,p+0xB0,16);
        double norm=0;
        for(int j=0;j<4;++j) norm+=double(out.orientation[j])*out.orientation[j];
        if(!_finite(norm) || fabs(norm-1)>0.01) return false;
        for(int j=0;j<3;++j) if(!_finite(out.position[j])) return false;
        std::memcpy(c, p + 0x174, 12);
        std::memcpy(r, p + 0x18C, 36);
        for(int i = 0; i < 3; ++i)
            if(!_finite(c[i])) return false;
        for(int i = 0; i < 9; ++i)
            if(!_finite(r[i])) return false;
        out.node = node;
        std::memcpy(out.center, c, 12);
        std::memcpy(out.rotation, r, 36);
        return true;
    }

    inline void ApplyUsageNode(const UsageNodeState& state, const DeckRigid::Transform& t, bool turning,
        const MovementControls::Vector* projectedPosition=NULL,const MovementControls::Vector* projectedCenter=NULL,
        const DeckOrientation::Result* angle=NULL)
    {
        if(!state.node) return;
        char* p = static_cast<char*>(state.node);
        if(projectedPosition && projectedCenter)
        {
            DeckLocalMotion::store(p+0x48,*projectedPosition);
            DeckLocalMotion::store(p+0x174,*projectedCenter);
        }
        else
        {
            DeckLocalMotion::store(p+0x48,t.point(DeckLocalMotion::load(state.position)));
            DeckLocalMotion::store(p+0x174,t.point(DeckLocalMotion::load(state.center)));
        }
        if(turning)
        {
            if(angle && angle->valid)
            {
                std::memcpy(p+0xB0,angle->q,16);
                if(angle->hasAxes) std::memcpy(p+0x18C,angle->axes.value,36);
                return;
            }
            const double a=cos(t.angle*0.5),b=sin(t.angle*0.5);
            const float* q=state.orientation;
            const double next[4]={a*q[0]-b*q[2],a*q[1]+b*q[3],a*q[2]+b*q[0],a*q[3]-b*q[1]};
            double norm=0;
            for(int j=0;j<4;++j) norm+=next[j]*next[j];
            float rotatedPose[4];
            for(int j=0;j<4;++j) rotatedPose[j]=static_cast<float>(next[j]/sqrt(norm));
            std::memcpy(p+0xB0,rotatedPose,16);
            DeckRigid::Matrix mat;
            std::memcpy(mat.value, state.rotation, 36);
            if(mat.valid())
            {
                const DeckRigid::Matrix rotated = mat.rotated(t);
                std::memcpy(p + 0x18C, rotated.value, 36);
            }
        }
    }

    inline void RestoreUsageNode(const UsageNodeState& state)
    {
        if(!state.node) return;
        char* p = static_cast<char*>(state.node);
        std::memcpy(p+0x48,state.position,12);
        std::memcpy(p+0xB0,state.orientation,16);
        std::memcpy(p + 0x174, state.center, 12);
        std::memcpy(p + 0x18C, state.rotation, 36);
    }

    struct LocationNodeState
    {
        void* node;
        float position[3], orientation[4];
        LocationNodeState() : node(NULL)
        {
            std::memset(position, 0, sizeof(position));
            std::memset(orientation, 0, sizeof(orientation));
        }
    };

    inline bool CaptureLocationNode(void* node, LocationNodeState& out)
    {
        if(!node) return false;
        const char* p = static_cast<const char*>(node);
        std::memcpy(out.position, p + 0x48, 12);
        std::memcpy(out.orientation, p + 0xB0, 16);
        double norm = 0;
        for(int j = 0; j < 4; ++j) norm += double(out.orientation[j]) * out.orientation[j];
        if(!_finite(norm) || fabs(norm - 1.0) > 0.01) return false;
        for(int j = 0; j < 3; ++j) if(!_finite(out.position[j])) return false;
        out.node = node;
        return true;
    }

    inline void ApplyLocationNode(const LocationNodeState& state, const DeckRigid::Transform& t, bool turning,
        const MovementControls::Vector* projected=NULL,const DeckOrientation::Result* angle=NULL)
    {
        if(!state.node) return;
        char* p = static_cast<char*>(state.node);
        float position[3];
        std::memcpy(position, state.position, 12);
        if(projected) DeckLocalMotion::store(position,*projected);
        else t.raw(position, true);
        std::memcpy(p + 0x48, position, 12);
        if(turning)
        {
            if(angle && angle->valid) { std::memcpy(p+0xB0,angle->q,16);return; }
            const double a = cos(t.angle * 0.5), b = sin(t.angle * 0.5);
            const float* q = state.orientation;
            const double next[4] = { a * q[0] - b * q[2], a * q[1] + b * q[3], a * q[2] + b * q[0], a * q[3] - b * q[1] };
            double norm = 0;
            for(int j = 0; j < 4; ++j) norm += next[j] * next[j];
            if(norm > 1e-12)
            {
                float rotatedPose[4];
                for(int j = 0; j < 4; ++j) rotatedPose[j] = static_cast<float>(next[j] / sqrt(norm));
                std::memcpy(p + 0xB0, rotatedPose, 16);
            }
        }
    }

    inline void RestoreLocationNode(const LocationNodeState& state)
    {
        if(!state.node) return;
        char* p = static_cast<char*>(state.node);
        std::memcpy(p + 0x48, state.position, 12);
        std::memcpy(p + 0xB0, state.orientation, 16);
    }

    struct TurretAimState
    {
        float curAimDir[3], rootAimDir[3], curAimTarget[3], aimTargetPos[3];
        TurretAimState()
        {
            std::memset(curAimDir, 0, sizeof(curAimDir));
            std::memset(rootAimDir, 0, sizeof(rootAimDir));
            std::memset(curAimTarget, 0, sizeof(curAimTarget));
            std::memset(aimTargetPos, 0, sizeof(aimTargetPos));
        }
    };

    inline bool CaptureTurretAim(const void* building, TurretAimState& out)
    {
        if(!building) return false;
        const char* b = static_cast<const char*>(building);
        std::memcpy(out.curAimDir, b + 0x44C, 12);
        std::memcpy(out.rootAimDir, b + 0x458, 12);
        std::memcpy(out.curAimTarget, b + 0x468, 12);
        std::memcpy(out.aimTargetPos, b + 0x4A8, 12);
        for(int i = 0; i < 3; ++i)
        {
            if(!_finite(out.curAimDir[i]) || !_finite(out.rootAimDir[i]) ||
               !_finite(out.curAimTarget[i]) || !_finite(out.aimTargetPos[i]))
                return false;
        }
        return true;
    }

    inline void ApplyTurretAim(void* building, const TurretAimState& state, const DeckRigid::Transform& t, bool turning)
    {
        if(!building) return;
        char* b = static_cast<char*>(building);
        float cTgt[3], aTgt[3];
        std::memcpy(cTgt, state.curAimTarget, 12);
        std::memcpy(aTgt, state.aimTargetPos, 12);
        t.raw(cTgt, true);
        t.raw(aTgt, true);
        std::memcpy(b + 0x468, cTgt, 12);
        std::memcpy(b + 0x4A8, aTgt, 12);
        if(turning)
        {
            float cDir[3], rDir[3];
            std::memcpy(cDir, state.curAimDir, 12);
            std::memcpy(rDir, state.rootAimDir, 12);
            t.raw(cDir, false);
            t.raw(rDir, false);
            std::memcpy(b + 0x44C, cDir, 12);
            std::memcpy(b + 0x458, rDir, 12);
        }
    }

    inline void RestoreTurretAim(void* building, const TurretAimState& state)
    {
        if(!building) return;
        char* b = static_cast<char*>(building);
        std::memcpy(b + 0x44C, state.curAimDir, 12);
        std::memcpy(b + 0x458, state.rootAimDir, 12);
        std::memcpy(b + 0x468, state.curAimTarget, 12);
        std::memcpy(b + 0x4A8, state.aimTargetPos, 12);
    }

    inline bool ElevatedTargetAccepted(double rawX, double rawY, double rawZ,
        double projX, double projY, double projZ,
        double maxHorizSq, double minDy, double maxDy)
    {
        if(!_finite(rawX) || !_finite(rawY) || !_finite(rawZ) ||
            !_finite(projX) || !_finite(projY) || !_finite(projZ) ||
            !_finite(maxHorizSq) || !_finite(minDy) || !_finite(maxDy))
            return false;
        const double dx = rawX - projX;
        const double dz = rawZ - projZ;
        return dx * dx + dz * dz <= maxHorizSq &&
            rawY >= projY + minDy && rawY <= projY + maxDy;
    }

    inline float ClampDeckBuildHeightOffset(float offset)
    {
        if(!_finite(offset))
            return 0.0f;
        if(offset < -64.0f)
            return -64.0f;
        if(offset > 80.0f)
            return 80.0f;
        return offset;
    }

    inline float StepDeckBuildHeightOffset(float current, int direction, bool fine, float dtSeconds)
    {
        const float safeCurrent = ClampDeckBuildHeightOffset(current);
        if(direction == 0 || !_finite(dtSeconds))
            return safeCurrent;
        float clampedDt = dtSeconds;
        if(clampedDt < 0.004f)
            clampedDt = 0.004f;
        else if(clampedDt > 0.05f)
            clampedDt = 0.05f;
        const float rate = fine ? 3.0f : 12.0f;
        const float dir = (direction > 0) ? 1.0f : -1.0f;
        return ClampDeckBuildHeightOffset(safeCurrent + dir * rate * clampedDt);
    }

    inline float SkyFortressCollisionBottomOffset()
    {
        return 0.0f;
    }

    inline double ClampSkyFortressBroadphaseMinY(double meshMinY, double rootY)
    {
        if(!_finite(meshMinY) || !_finite(rootY))
            return rootY;
        return (meshMinY < rootY - 2.0) ? (rootY - 2.0) : meshMinY;
    }

    static const size_t TASK_BED_POSE_MIN_SPAN = 0xC8;
    static const size_t TASK_BED_POS_OFFSET = 0xA4;
    static const size_t TASK_BED_ROT_OFFSET = 0xB0;

    struct TaskPoseState
    {
        void* task;
        float position[3];
        float orientation[4];
        TaskPoseState() : task(NULL)
        {
            std::memset(position, 0, sizeof(position));
            std::memset(orientation, 0, sizeof(orientation));
        }
    };

    inline bool CaptureTaskBedPose(void* task, TaskPoseState& out)
    {
        if(!task) return false;
        const char* p = static_cast<const char*>(task);
        float pos[3];
        float ori[4];
        std::memcpy(pos, p + TASK_BED_POS_OFFSET, 12);
        std::memcpy(ori, p + TASK_BED_ROT_OFFSET, 16);
        for(int i = 0; i < 3; ++i)
            if(!_finite(pos[i])) return false;
        for(int i = 0; i < 4; ++i)
            if(!_finite(ori[i])) return false;
        // Task_UseBed::run treats ZERO as "not yet started — run start()".
        if(pos[0] == 0.0f && pos[1] == 0.0f && pos[2] == 0.0f) return false;
        double norm = 0.0;
        for(int i = 0; i < 4; ++i)
            norm += double(ori[i]) * double(ori[i]);
        if(!_finite(norm) || std::fabs(norm - 1.0) > 0.02) return false;
        out.task = task;
        std::memcpy(out.position, pos, 12);
        std::memcpy(out.orientation, ori, 16);
        return true;
    }

    inline void ApplyTaskBedPose(const TaskPoseState& state, const DeckRigid::Transform& t, bool turning,
        const MovementControls::Vector* projectedPosition = NULL)
    {
        if(!state.task) return;
        char* p = static_cast<char*>(state.task);
        const MovementControls::Vector nextPos = projectedPosition
            ? *projectedPosition
            : t.point(DeckLocalMotion::load(state.position));
        DeckLocalMotion::store(p + TASK_BED_POS_OFFSET, nextPos);
        if(turning)
        {
            const double a = cos(t.angle * 0.5);
            const double b = sin(t.angle * 0.5);
            const float* q = state.orientation;
            const double next[4] = {
                a * q[0] - b * q[2],
                a * q[1] + b * q[3],
                a * q[2] + b * q[0],
                a * q[3] - b * q[1]
            };
            double norm = 0.0;
            for(int i = 0; i < 4; ++i) norm += next[i] * next[i];
            const double scale = 1.0 / std::sqrt(norm);
            float rotated[4];
            for(int i = 0; i < 4; ++i)
                rotated[i] = static_cast<float>(next[i] * scale);
            std::memcpy(p + TASK_BED_ROT_OFFSET, rotated, 16);
        }
    }

    inline void RestoreTaskBedPose(const TaskPoseState& state)
    {
        if(!state.task) return;
        char* p = static_cast<char*>(state.task);
        std::memcpy(p + TASK_BED_POS_OFFSET, state.position, 12);
        std::memcpy(p + TASK_BED_ROT_OFFSET, state.orientation, 16);
    }
}
