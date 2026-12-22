// SPDX-License-Identifier: GPL-3.0-or-later
// Engine-independent movement controls, also used by the native test executable.
#pragma once
#include <cmath>
#include <cstdlib>
#include <cerrno>
#include <cctype>
#include <float.h>
#include <string>

namespace MovementControls
{
    const double MIN_STEP = 0.1;
    const double MAX_STEP = 100.0;

    struct Vector
    {
        double x, y, z;
        Vector(double a = 0, double b = 0, double c = 0) : x(a), y(b), z(c) {}
        Vector operator+(const Vector& b) const { return Vector(x + b.x, y + b.y, z + b.z); }
        Vector operator-(const Vector& b) const { return Vector(x - b.x, y - b.y, z - b.z); }
        Vector operator*(double scale) const { return Vector(x * scale, y * scale, z * scale); }
        double dot(const Vector& b) const { return x * b.x + y * b.y + z * b.z; }
        bool finite() const { return _finite(x) && _finite(y) && _finite(z); }
    };

    enum Direction { FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN };

    inline bool ParseStep(const std::string& text, double& result)
    {
        const char* start = text.c_str();
        char* end = NULL;
        errno = 0;
        const double value = std::strtod(start, &end);
        if (end == start || errno == ERANGE || !_finite(value)) return false;
        while (*end && std::isspace(static_cast<unsigned char>(*end))) ++end;
        if (*end || value < MIN_STEP || value > MAX_STEP) return false;
        result = value;
        return true;
    }

    inline bool HorizontalAxes(double w, double x, double y, double z,
        Vector& forward, Vector& right)
    {
        if (!_finite(w) || !_finite(x) || !_finite(y) || !_finite(z)) return false;
        const double norm = std::sqrt(w*w + x*x + y*y + z*z);
        if (!_finite(norm) || norm < 1e-8) return false;
        w /= norm; x /= norm; y /= norm; z /= norm;
        const double fx = 2.0 * (x*z + w*y);
        const double fz = 1.0 - 2.0 * (x*x + y*y);
        const double length = std::sqrt(fx*fx + fz*fz);
        if (!_finite(length) || length < 1e-6) return false;
        forward = Vector(fx / length, 0, fz / length);
        right = Vector(forward.z, 0, -forward.x);
        return true;
    }

    class Session
    {
        bool m_active, m_canUndo;
        Vector m_origin, m_previous, m_forward, m_right;
    public:
        Session() : m_active(false), m_canUndo(false) {}
        void clear() { m_active = m_canUndo = false; }
        bool begin(const Vector& origin, double w, double x, double y, double z)
        {
            Vector forward, right;
            if (!origin.finite() || !HorizontalAxes(w, x, y, z, forward, right)) return false;
            m_origin = origin; m_forward = forward; m_right = right;
            m_previous = origin; m_active = true; m_canUndo = false;
            return true;
        }
        bool active() const { return m_active; }
        bool canUndo() const { return m_active && m_canUndo; }
        const Vector& origin() const { return m_origin; }
        const Vector& previous() const { return m_previous; }
        const Vector& forward() const { return m_forward; }
        const Vector& right() const { return m_right; }
        bool orient(double w,double x,double y,double z)
        {
            Vector forward,right;if(!m_active || !HorizontalAxes(w,x,y,z,forward,right)) return false;
            m_forward=forward;m_right=right;return true;
        }
        void remember(const Vector& before) { m_previous = before; m_canUndo = true; }
        void finishUndo() { m_canUndo = false; }
        bool destination(const Vector& current, Direction direction, double step, Vector& out) const
        {
            if (!m_active || !current.finite() || !_finite(step)
                || step < MIN_STEP || step > MAX_STEP) return false;
            Vector axis;
            switch (direction)
            {
                case FORWARD: axis = m_forward; break;
                case BACKWARD: axis = m_forward * -1.0; break;
                case LEFT: axis = m_right * -1.0; break;
                case RIGHT: axis = m_right; break;
                case UP: axis = Vector(0, 1, 0); break;
                case DOWN: axis = Vector(0, -1, 0); break;
                default: return false;
            }
            out = current + axis * step;
            return out.finite();
        }
    };
}
