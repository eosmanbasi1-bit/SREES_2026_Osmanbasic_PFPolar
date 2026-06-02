#include "PowerFlowSolver.h"

#include <cmath>
#include <iostream>

PowerFlowResult PowerFlowSolver::solve(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches)
{
    PowerFlowResult result;

    const auto yBus = YBusBuilder::buildDenseYBus(buses, branches);

    result.voltages.reserve(buses.size());
    result.angles.reserve(buses.size());

    for (const auto& bus : buses)
    {
        result.voltages.push_back(bus.voltage);
        result.angles.push_back(bus.angle);
    }

    std::cout << std::endl;
    std::cout << "PowerFlowSolver: inicijalizacija uspjesna." << std::endl;
    std::cout << "Broj cvorova u solveru: " << buses.size() << std::endl;
    std::cout << "Broj grana u solveru: " << branches.size() << std::endl;

    result.converged = false;
    result.iterations = 0;
    result.maxMismatch = 0.0;

    return result;
}

double PowerFlowSolver::calculateNetP(const Bus& bus) const
{
    return bus.pg - bus.pl;
}

double PowerFlowSolver::calculateNetQ(const Bus& bus) const
{
    return bus.qg - bus.ql;
}