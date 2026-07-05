#pragma once

#include <cmath>

struct Branch
{
    int from = 0;
    int to = 0;

    double r = 0.0;
    double x = 0.0;
    double b = 0.0;

    // Tap je postavljen na "from" strani grane.
    // Za obican vod: tapMagnitude = 1.0 i phaseShiftDegrees = 0.0.
    double tapMagnitude = 1.0;
    double phaseShiftDegrees = 0.0;

    bool hasTransformerModel() const
    {
        return std::abs(tapMagnitude - 1.0) > 1e-12
            || std::abs(phaseShiftDegrees) > 1e-12;
    }
};