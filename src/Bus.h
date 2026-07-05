#pragma once

#include <string>

enum class BusType
{
    Slack,
    PV,
    PQ
};

struct Bus
{
    int id = 0;
    BusType type = BusType::PQ;

    double voltage = 1.0;
    double angle = 0.0;

    double pg = 0.0;
    double qg = 0.0;
    double pl = 0.0;
    double ql = 0.0;

    // Shunt admitansa direktno prikljucena na cvor:
    // Ysh = gSh + j bSh.
    double gSh = 0.0;
    double bSh = 0.0;

    // Ogranicenja reaktivne snage generatora.
    // Aktivna su samo kada hasReactivePowerLimits == true.
    double qMin = 0.0;
    double qMax = 0.0;
    bool hasReactivePowerLimits = false;
};
