#include "PowerFlowSolver.h"

#include <cmath>
#include <iostream>

PowerFlowResult PowerFlowSolver::solve(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches)
{
    PowerFlowResult result;

    const auto yBus = YBusBuilder::buildDenseYBus(buses, branches);
    const auto stateVariableIndices = buildStateVariableIndices(buses);
    const auto jacobian = buildJacobianSkeleton(stateVariableIndices);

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
    std::cout << "Nepoznate promjenljive stanja:" << std::endl;

    for (const auto busIndex : stateVariableIndices.angleBusIndices)
    {
        std::cout << "delta za Bus " << buses[busIndex].id << std::endl;
    }

    for (const auto busIndex : stateVariableIndices.voltageBusIndices)
    {
        std::cout << "V za Bus " << buses[busIndex].id << std::endl;
    }

    std::vector<PowerMismatch> mismatches;
    mismatches.reserve(buses.size());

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
        mismatches.push_back(mismatch);

        std::cout << "Bus " << buses[i].id
            << " Pcalc=" << calculatedPower.p
            << " Qcalc=" << calculatedPower.q
            << " Pnet=" << calculateNetP(buses[i])
            << " Qnet=" << calculateNetQ(buses[i])
            << " dP=" << mismatch.deltaP
            << " dQ=" << mismatch.deltaQ
            << std::endl;
    }

    const auto mismatchVector = buildMismatchVector(buses, mismatches);

    std::cout << std::endl;
    std::cout << "Newton-Raphson mismatch vektor:" << std::endl;

    for (int i = 0; i < static_cast<int>(mismatchVector.size()); ++i)
    {
        std::cout << "mismatch[" << i << "] = " << mismatchVector[i] << std::endl;
    }

    std::cout << std::endl;
    std::cout << "Jacobian matrica - kostur:" << std::endl;

    for (const auto& row : jacobian.values)
    {
        for (const auto value : row)
        {
            std::cout << value << " ";
        }

        std::cout << std::endl;
    }

    result.converged = false;
    result.iterations = 0;
    result.maxMismatch = 0.0;

    for (const auto& value : mismatchVector)
    {
        result.maxMismatch = std::max(result.maxMismatch, std::abs(value));
    }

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

std::vector<double> PowerFlowSolver::buildMismatchVector(
    const std::vector<Bus>& buses,
    const std::vector<PowerMismatch>& mismatches) const
{
    std::vector<double> mismatchVector;

    // Prvo idu deltaP za sve PV i PQ cvorove.
    // Slack cvor se preskace.
    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        if (buses[i].type == BusType::PV || buses[i].type == BusType::PQ)
        {
            mismatchVector.push_back(mismatches[i].deltaP);
        }
    }

    // Zatim idu deltaQ samo za PQ cvorove.
    // PV cvor nema deltaQ jednacinu jer mu je zadat modul napona.
    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        if (buses[i].type == BusType::PQ)
        {
            mismatchVector.push_back(mismatches[i].deltaQ);
        }
    }

    return mismatchVector;
}

StateVariableIndices PowerFlowSolver::buildStateVariableIndices(
    const std::vector<Bus>& buses) const
{
    StateVariableIndices indices;

    // Uglovi su nepoznati za sve cvorove osim slack cvora.
    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        if (buses[i].type == BusType::PV || buses[i].type == BusType::PQ)
        {
            indices.angleBusIndices.push_back(i);
        }
    }

    // Moduli napona su nepoznati samo za PQ cvorove.
    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        if (buses[i].type == BusType::PQ)
        {
            indices.voltageBusIndices.push_back(i);
        }
    }

    return indices;
}

JacobianMatrix PowerFlowSolver::buildJacobianSkeleton(
    const StateVariableIndices& stateVariableIndices) const
{
    JacobianMatrix jacobian;

    const int numberOfUnknowns =
        static_cast<int>(stateVariableIndices.angleBusIndices.size() +
            stateVariableIndices.voltageBusIndices.size());

    jacobian.values.resize(
        numberOfUnknowns,
        std::vector<double>(numberOfUnknowns, 0.0));

    return jacobian;
}