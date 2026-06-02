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

    std::cout << std::endl;
    std::cout << "Izracunate snage po cvorovima:" << std::endl;

    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        const auto calculatedPower = calculatePowerAtBus(
            i,
            result.voltages,
            result.angles,
            yBus);

        const auto mismatch = calculateMismatch(buses[i], calculatedPower);

        std::cout << "Bus " << buses[i].id
            << " Pcalc=" << calculatedPower.p
            << " Qcalc=" << calculatedPower.q
            << " Pnet=" << calculateNetP(buses[i])
            << " Qnet=" << calculateNetQ(buses[i])
            << " dP=" << mismatch.deltaP
            << " dQ=" << mismatch.deltaQ
            << std::endl;
    }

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

CalculatedPower PowerFlowSolver::calculatePowerAtBus(
    int busIndex,
    const std::vector<double>& voltages,
    const std::vector<double>& angles,
    const YBusBuilder::ComplexMatrix& yBus) const
{
    CalculatedPower power;

    const int n = static_cast<int>(voltages.size());

    const double vi = voltages[busIndex];
    const double angleI = angles[busIndex];

    for (int j = 0; j < n; ++j)
    {
        const double vj = voltages[j];
        const double angleJ = angles[j];

        const double gij = yBus[busIndex][j].real();
        const double bij = yBus[busIndex][j].imag();

        const double angleDifference = angleI - angleJ;

        power.p += vi * vj *
            (gij * std::cos(angleDifference) + bij * std::sin(angleDifference));

        power.q += vi * vj *
            (gij * std::sin(angleDifference) - bij * std::cos(angleDifference));
    }

    return power;
}

PowerMismatch PowerFlowSolver::calculateMismatch(
    const Bus& bus,
    const CalculatedPower& calculatedPower) const
{
    PowerMismatch mismatch;

    mismatch.deltaP = calculateNetP(bus) - calculatedPower.p;
    mismatch.deltaQ = calculateNetQ(bus) - calculatedPower.q;

    return mismatch;
}