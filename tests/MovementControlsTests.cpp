// SPDX-License-Identifier: GPL-3.0-or-later
#include "MovementControls.h"
#include <cstdio>
#include <limits>
#include <stdexcept>

using namespace MovementControls;

void Check(bool condition, const char* label)
{
    if (!condition) throw std::runtime_error(label);
}

bool Near(const Vector& a, const Vector& b)
{
    const Vector delta = a - b;
    return delta.dot(delta) < 1e-10;
}

int main()
{
    try
    {
        double step = 7.0;
        Check(ParseStep(" 2.5 ", step) && step == 2.5, "decimal and whitespace");
        Check(ParseStep("0.1", step) && step == MIN_STEP, "minimum accepted");
        Check(ParseStep("100", step) && step == MAX_STEP, "maximum accepted");
        Check(ParseStep("1e1", step) && step == 10, "finite exponent input");
        const char* invalid[] = { "", " ", "0", "-1", "0.099", "100.01", "2m", "nan", "inf", "1e309", "2 3" };
        for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
        {
            step = 7.0;
            Check(!ParseStep(invalid[i], step) && step == 7.0, "invalid input preserves previous step");
        }

        Session session;
        const Vector origin(5, 7, 11);
        Vector result;
        Check(!session.destination(origin, FORWARD, 10, result), "unlocked movement rejected");
        Check(session.begin(origin, 1, 0, 0, 0), "lock identity rotation");
        const Direction directions[] = { FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN };
        const Vector offsets[] = { Vector(0,0,10), Vector(0,0,-10), Vector(-10,0,0),
            Vector(10,0,0), Vector(0,10,0), Vector(0,-10,0) };
        for (int i = 0; i < 6; ++i)
        {
            Check(session.destination(origin, directions[i], 10, result), "direction accepted");
            Check(Near(result, origin + offsets[i]), "six direction mapping");
        }

        const double half = std::sqrt(0.5);
        Check(session.begin(origin, half, 0, half, 0), "lock yaw 90 degrees");
        Check(session.destination(origin, FORWARD, 10, result) && Near(result, origin + Vector(10,0,0)), "forward follows building yaw");
        Check(session.destination(origin, RIGHT, 10, result) && Near(result, origin + Vector(0,0,-10)), "right follows building yaw");
        Check(session.begin(origin, half*2, 0, half*2, 0), "non-unit quaternion accepted");
        Check(session.destination(origin, FORWARD, 10, result) && Near(result, origin + Vector(10,0,0)), "quaternion normalized");
        Check(session.begin(origin, std::cos(0.25), std::sin(0.25), 0, 0), "pitched target accepted");
        Check(session.destination(origin, FORWARD, 10, result) && Near(result, origin + Vector(0,0,10)), "horizontal buttons preserve height");

        Check(session.begin(origin, 1, 0, 0, 0), "new origin captured");
        session.remember(origin);
        Check(session.destination(origin, FORWARD, 10, result), "first move");
        const Vector first = result;
        session.remember(first);
        Check(session.destination(first, RIGHT, 3, result), "consecutive move allowed");
        Check(Near(result, Vector(8,7,21)), "consecutive movement accumulates");
        Check(Near(session.origin(), origin), "reset point survives multiple moves");
        Check(session.canUndo() && Near(session.previous(), first), "undo returns to immediately previous position");
        session.remember(result);
        Check(Near(session.origin(), origin) && Near(session.previous(), Vector(8,7,21)), "reset can be undone without changing reset point");
        session.finishUndo();
        Check(!session.canUndo(), "one-step undo consumed");
        session.clear();
        Check(!session.active() && !session.canUndo(), "unlock clears controls");
        Check(!session.begin(origin, 0, 0, 0, 0), "zero quaternion rejected");
        Check(!session.begin(origin, std::numeric_limits<double>::quiet_NaN(), 0, 0, 0), "non-finite quaternion rejected");
        Check(!session.begin(origin, half, half, 0, 0), "vertical forward axis rejected");
        Check(session.begin(Vector(-8, 12, 4), 1, 0, 0, 0)
            && Near(session.origin(), Vector(-8,12,4)), "switching target captures a new reset point");
        std::puts("PASS: step validation, six directions, yaw, horizontal projection, consecutive moves, undo/reset state, invalid inputs.");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        return 1;
    }
}
