#pragma once

#include "Bus.h"
#include "Branch.h"
#include "YBusBuilder.h"

#include <vector>

struct PowerFlowResult
{
    bool converged = false;
    int iterations = 0;
    double maxMismatch = 0.0;

    std::vector<double> voltages;
    std::vector<double> angles;
};

class PowerFlowSolver
{
public:
    PowerFlowResult solve(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches);

private:
    double calculateNetP(const Bus& bus) const;
    double calculateNetQ(const Bus& bus) const;
};