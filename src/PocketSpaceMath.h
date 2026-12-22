// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
#include <cfloat>
#include <set>

namespace PocketSpaceMath
{
    struct Vec3
    {
        double x, y, z;
        Vec3() : x(0.0), y(0.0), z(0.0) {}
        Vec3(double xx, double yy, double zz) : x(xx), y(yy), z(zz) {}
        bool finite() const
        {
            return _finite(x) != 0 && _finite(y) != 0 && _finite(z) != 0;
        }
        Vec3 operator+(const Vec3& r) const { return Vec3(x + r.x, y + r.y, z + r.z); }
        Vec3 operator-(const Vec3& r) const { return Vec3(x - r.x, y - r.y, z - r.z); }
        Vec3 operator*(double s) const { return Vec3(x * s, y * s, z * s); }
        double dot(const Vec3& r) const { return x * r.x + y * r.y + z * r.z; }
        double lengthSq() const { return x * x + y * y + z * z; }
    };

    struct Quat
    {
        double w, x, y, z;
        Quat() : w(1.0), x(0.0), y(0.0), z(0.0) {}
        Quat(double ww, double xx, double yy, double zz) : w(ww), x(xx), y(yy), z(zz) {}
        static Quat fromYaw(double rad)
        {
            const double half = rad * 0.5;
            return Quat(std::cos(half), 0.0, std::sin(half), 0.0);
        }
        static Quat mul(const Quat& a, const Quat& b)
        {
            return Quat(
                a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
                a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w
            );
        }
        Vec3 rotateVec(const Vec3& v) const
        {
            const Vec3 u(x, y, z);
            const Vec3 uv(
                u.y * v.z - u.z * v.y,
                u.z * v.x - u.x * v.z,
                u.x * v.y - u.y * v.x
            );
            const Vec3 uuv(
                u.y * uv.z - u.z * uv.y,
                u.z * uv.x - u.x * uv.z,
                u.x * uv.y - u.y * uv.x
            );
            return v + (uv * (2.0 * w)) + (uuv * 2.0);
        }
    };

    struct Aabb
    {
        Vec3 minP, maxP;
        Aabb() : minP(1.0, 1.0, 1.0), maxP(-1.0, -1.0, -1.0) {}
        Aabb(const Vec3& mn, const Vec3& mx) : minP(mn), maxP(mx) {}
        bool valid() const
        {
            return minP.finite() && maxP.finite() &&
                minP.x <= maxP.x && minP.y <= maxP.y && minP.z <= maxP.z;
        }
        bool contains(const Vec3& p) const
        {
            if (!valid() || !p.finite()) return false;
            return p.x >= minP.x && p.x <= maxP.x &&
                   p.y >= minP.y && p.y <= maxP.y &&
                   p.z >= minP.z && p.z <= maxP.z;
        }
        void expand(const Vec3& p, double pad)
        {
            if (!p.finite()) return;
            if (!valid())
            {
                minP = Vec3(p.x - pad, p.y - pad, p.z - pad);
                maxP = Vec3(p.x + pad, p.y + pad, p.z + pad);
                return;
            }
            if (p.x - pad < minP.x) minP.x = p.x - pad;
            if (p.y - pad < minP.y) minP.y = p.y - pad;
            if (p.z - pad < minP.z) minP.z = p.z - pad;
            if (p.x + pad > maxP.x) maxP.x = p.x + pad;
            if (p.y + pad > maxP.y) maxP.y = p.y + pad;
            if (p.z + pad > maxP.z) maxP.z = p.z + pad;
        }
    };

    struct Frame
    {
        Vec3 pocketOrigin, visualOrigin;
        double yaw, c, s;
        Aabb pocketBounds;

        Frame() : yaw(0.0), c(1.0), s(0.0) {}
        Frame(const Vec3& pocketOrig, const Vec3& visualOrig, double yawRad, const Aabb& bounds)
            : pocketOrigin(pocketOrig), visualOrigin(visualOrig), yaw(yawRad),
              c(std::cos(yawRad)), s(std::sin(yawRad)), pocketBounds(bounds) {}

        // Right-handed Y-up yaw: q = (cos(a/2), 0, sin(a/2), 0) maps (x,y,z) -> (c*x + s*z, y, -s*x + c*z)
        Vec3 toVisualPoint(const Vec3& p) const
        {
            const Vec3 d = p - pocketOrigin;
            return Vec3(
                visualOrigin.x + c * d.x + s * d.z,
                visualOrigin.y + d.y,
                visualOrigin.z - s * d.x + c * d.z
            );
        }

        Vec3 toPocketPoint(const Vec3& v) const
        {
            const Vec3 d = v - visualOrigin;
            return Vec3(
                pocketOrigin.x + c * d.x - s * d.z,
                pocketOrigin.y + d.y,
                pocketOrigin.z + s * d.x + c * d.z
            );
        }

        Vec3 toVisualDir(const Vec3& d) const
        {
            return Vec3(c * d.x + s * d.z, d.y, -s * d.x + c * d.z);
        }

        Vec3 toPocketDir(const Vec3& d) const
        {
            return Vec3(c * d.x - s * d.z, d.y, s * d.x + c * d.z);
        }

        Quat toVisualQuat(const Quat& q) const
        {
            return Quat::mul(Quat::fromYaw(yaw), q);
        }

        Vec3 ogreWorldToVisualDerived(const Vec3& derivedPos, const Vec3& relativeOrigin) const
        {
            const Vec3 world = derivedPos + relativeOrigin;
            return toVisualPoint(world) - relativeOrigin;
        }

        Vec3 ogreRestoreLocalPos(const Vec3& savedLocalPos, const Vec3& shiftOrigin,
            const Vec3& currentOrigin, bool parentIsRoot) const
        {
            if (!parentIsRoot) return savedLocalPos;
            return savedLocalPos - (currentOrigin - shiftOrigin);
        }
    };

    struct TargetKey
    {
        unsigned int container, containerSerial, index, serial;
        TargetKey() : container(0), containerSerial(0), index(0), serial(0) {}
        TargetKey(unsigned int c, unsigned int cs, unsigned int i, unsigned int s)
            : container(c), containerSerial(cs), index(i), serial(s) {}

        bool valid() const { return index != 0 || serial != 0 || container != 0; }

        bool operator==(const TargetKey& o) const
        {
            return container == o.container && containerSerial == o.containerSerial &&
                   index == o.index && serial == o.serial;
        }
        bool operator<(const TargetKey& o) const
        {
            if (container != o.container) return container < o.container;
            if (containerSerial != o.containerSerial) return containerSerial < o.containerSerial;
            if (index != o.index) return index < o.index;
            return serial < o.serial;
        }
    };

    enum Mode
    {
        MODE_OFF = 0,
        MODE_STATIC_OFFSET = 1,
        MODE_ORBIT_ROTATE = 2,
        MODE_DISTANT_5000 = 3
    };

    inline Frame ComputeModeFrame(Mode mode, const Vec3& anchor, const Aabb& bounds, double elapsedSec)
    {
        if (mode == MODE_STATIC_OFFSET)
            return Frame(anchor, anchor + Vec3(300.0, 150.0, 0.0), 0.5235987755982988, bounds);
        if (mode == MODE_ORBIT_ROTATE)
        {
            const Vec3 vis(
                anchor.x + 300.0 + 80.0 * std::cos(elapsedSec * 0.4),
                anchor.y + 150.0 + 25.0 * std::sin(elapsedSec * 0.6),
                anchor.z + 80.0 * std::sin(elapsedSec * 0.4)
            );
            return Frame(anchor, vis, elapsedSec * 0.25, bounds);
        }
        if (mode == MODE_DISTANT_5000)
            return Frame(anchor, anchor + Vec3(5000.0, 200.0, 0.0), 0.7853981633974483, bounds);
        return Frame(anchor, anchor, 0.0, bounds);
    }

    template<class NodePtr>
    inline bool HasShiftedAncestor(NodePtr node, const std::set<NodePtr>& shiftedSet)
    {
        if (!node) return false;
        for (NodePtr p = node->getParent(); p != NULL; p = p->getParent())
        {
            if (shiftedSet.find(p) != shiftedSet.end()) return true;
        }
        return false;
    }
}
