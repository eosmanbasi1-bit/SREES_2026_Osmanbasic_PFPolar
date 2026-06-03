#include "PowerFlowSolver.h"

#include "Bus.h"
#include "Branch.h"
#include "YBusBuilder.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <iostream>
#include <string>

#include <dense/Matrix.h>

namespace
{
    std::string busTypeToString(BusType busType)
    {
        if (busType == BusType::Slack)
        {
            return "SLACK";
        }

        if (busType == BusType::PV)
        {
            return "PV";
        }

        if (busType == BusType::PQ)
        {
            return "PQ";
        }

        return "UNKNOWN";
    }
}

PowerFlowResult PowerFlowSolver::solve(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches)
{
    PowerFlowResult result;

    const int maxIterations = 20;
    const double tolerance = 1e-6;

    const auto yBus = YBusBuilder::buildDenseYBus(buses, branches);
    const auto stateVariableIndices = buildStateVariableIndices(buses);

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

    std::cout << std::endl;
    std::cout << "================ NEWTON-RAPHSON ITERACIJE ================" << std::endl;

    for (int iteration = 0; iteration < maxIterations; ++iteration)
    {
        std::vector<PowerMismatch> mismatches;
        mismatches.reserve(buses.size());

        std::vector<CalculatedPower> calculatedPowers;
        calculatedPowers.reserve(buses.size());

        std::cout << std::endl;
        std::cout << "Iteracija " << iteration + 1 << std::endl;
        std::cout << "Izracunate snage po cvorovima:" << std::endl;

        for (int i = 0; i < static_cast<int>(buses.size()); ++i)
        {
            const auto calculatedPower = calculatePowerAtBus(
                i,
                result.voltages,
                result.angles,
                yBus);

            calculatedPowers.push_back(calculatedPower);

            const auto mismatch = calculateMismatch(buses[i], calculatedPower);
            mismatches.push_back(mismatch);

            std::cout << "Bus " << buses[i].id
                << " type=" << busTypeToString(buses[i].type)
                << " Pcalc=" << calculatedPower.p
                << " Qcalc=" << calculatedPower.q
                << " Pnet=" << calculateNetP(buses[i])
                << " Qnet=" << calculateNetQ(buses[i])
                << " dP=" << mismatch.deltaP
                << " dQ=" << mismatch.deltaQ
                << std::endl;
        }

        const auto mismatchVector = buildMismatchVector(buses, mismatches);

        result.maxMismatch = 0.0;

        for (const auto& value : mismatchVector)
        {
            result.maxMismatch = std::max(result.maxMismatch, std::abs(value));
        }

        result.iterations = iteration + 1;

        std::cout << std::endl;
        std::cout << "Newton-Raphson mismatch vektor:" << std::endl;

        for (int i = 0; i < static_cast<int>(mismatchVector.size()); ++i)
        {
            std::cout << "mismatch[" << i << "] = " << mismatchVector[i] << std::endl;
        }

        std::cout << "Max mismatch = " << result.maxMismatch << std::endl;

        if (result.maxMismatch < tolerance)
        {
            result.converged = true;

            std::cout << std::endl;
            std::cout << "Newton-Raphson je konvergirao." << std::endl;
            std::cout << "Broj iteracija: " << result.iterations << std::endl;

            break;
        }

        const auto jacobian = buildJacobian(
            result.voltages,
            result.angles,
            yBus,
            calculatedPowers,
            stateVariableIndices);

        std::cout << std::endl;
        std::cout << "Jacobian matrica:" << std::endl;

        for (const auto& row : jacobian.values)
        {
            for (const auto value : row)
            {
                std::cout << value << " ";
            }

            std::cout << std::endl;
        }

        const auto correctionVector = solveLinearSystemWithNatIdDense(
            jacobian,
            mismatchVector);

        std::cout << std::endl;
        std::cout << "Korekcioni vektor dx:" << std::endl;

        for (int i = 0; i < static_cast<int>(correctionVector.size()); ++i)
        {
            std::cout << "dx[" << i << "] = " << correctionVector[i] << std::endl;
        }

        applyCorrection(
            result.voltages,
            result.angles,
            stateVariableIndices,
            correctionVector);

        std::cout << std::endl;
        std::cout << "Novo stanje nakon korekcije:" << std::endl;

        for (int i = 0; i < static_cast<int>(buses.size()); ++i)
        {
            const double angleDegrees =
                result.angles[i] * 180.0 / 3.14159265358979323846;

            std::cout << "Bus " << buses[i].id
                << " type=" << busTypeToString(buses[i].type)
                << " V=" << result.voltages[i]
                << " angle(rad)=" << result.angles[i]
                << " angle(deg)=" << angleDegrees
                << std::endl;
        }
    }

    if (!result.converged)
    {
        std::cout << std::endl;
        std::cout << "Newton-Raphson nije konvergirao u zadatom broju iteracija." << std::endl;
    }

    std::cout << std::endl;
    std::cout << "================ KONACNI REZULTATI NAPONA ================" << std::endl;

    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        const double angleDegrees =
            result.angles[i] * 180.0 / 3.14159265358979323846;

        std::cout << "Bus " << buses[i].id
            << " type=" << busTypeToString(buses[i].type)
            << " V=" << result.voltages[i]
            << " angle(rad)=" << result.angles[i]
            << " angle(deg)=" << angleDegrees
            << std::endl;
    }

    std::cout << std::endl;
    std::cout << "================ KONACNE SNAGE PO CVOROVIMA ================" << std::endl;

    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        const auto calculatedPower = calculatePowerAtBus(
            i,
            result.voltages,
            result.angles,
            yBus);

        const auto mismatch = calculateMismatch(buses[i], calculatedPower);

        std::cout << "Bus " << buses[i].id
            << " type=" << busTypeToString(buses[i].type)
            << " Pcalc=" << calculatedPower.p
            << " Qcalc=" << calculatedPower.q
            << " Pnet=" << calculateNetP(buses[i])
            << " Qnet=" << calculateNetQ(buses[i])
            << " dP=" << mismatch.deltaP
            << " dQ=" << mismatch.deltaQ
            << std::endl;
    }

    printBranchPowerFlows(
        buses,
        branches,
        result.voltages,
        result.angles);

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

    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        if (buses[i].type == BusType::PV || buses[i].type == BusType::PQ)
        {
            mismatchVector.push_back(mismatches[i].deltaP);
        }
    }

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

    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        if (buses[i].type == BusType::PV || buses[i].type == BusType::PQ)
        {
            indices.angleBusIndices.push_back(i);
        }
    }

    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        if (buses[i].type == BusType::PQ)
        {
            indices.voltageBusIndices.push_back(i);
        }
    }

    return indices;
}

JacobianMatrix PowerFlowSolver::buildJacobian(
    const std::vector<double>& voltages,
    const std::vector<double>& angles,
    const YBusBuilder::ComplexMatrix& yBus,
    const std::vector<CalculatedPower>& calculatedPowers,
    const StateVariableIndices& stateVariableIndices) const
{
    JacobianMatrix jacobian;

    const int numberOfAngleVariables =
        static_cast<int>(stateVariableIndices.angleBusIndices.size());

    const int numberOfVoltageVariables =
        static_cast<int>(stateVariableIndices.voltageBusIndices.size());

    const int numberOfUnknowns = numberOfAngleVariables + numberOfVoltageVariables;

    jacobian.values.resize(
        numberOfUnknowns,
        std::vector<double>(numberOfUnknowns, 0.0));

    for (int row = 0; row < numberOfAngleVariables; ++row)
    {
        const int rowBusIndex = stateVariableIndices.angleBusIndices[row];

        for (int column = 0; column < numberOfAngleVariables; ++column)
        {
            const int columnBusIndex = stateVariableIndices.angleBusIndices[column];

            jacobian.values[row][column] = calculateHElement(
                rowBusIndex,
                columnBusIndex,
                voltages,
                angles,
                yBus,
                calculatedPowers);
        }
    }

    for (int row = 0; row < numberOfAngleVariables; ++row)
    {
        const int rowBusIndex = stateVariableIndices.angleBusIndices[row];

        for (int column = 0; column < numberOfVoltageVariables; ++column)
        {
            const int columnBusIndex = stateVariableIndices.voltageBusIndices[column];

            jacobian.values[row][numberOfAngleVariables + column] = calculateNElement(
                rowBusIndex,
                columnBusIndex,
                voltages,
                angles,
                yBus,
                calculatedPowers);
        }
    }

    for (int row = 0; row < numberOfVoltageVariables; ++row)
    {
        const int rowBusIndex = stateVariableIndices.voltageBusIndices[row];

        for (int column = 0; column < numberOfAngleVariables; ++column)
        {
            const int columnBusIndex = stateVariableIndices.angleBusIndices[column];

            jacobian.values[numberOfAngleVariables + row][column] = calculateMElement(
                rowBusIndex,
                columnBusIndex,
                voltages,
                angles,
                yBus,
                calculatedPowers);
        }
    }

    for (int row = 0; row < numberOfVoltageVariables; ++row)
    {
        const int rowBusIndex = stateVariableIndices.voltageBusIndices[row];

        for (int column = 0; column < numberOfVoltageVariables; ++column)
        {
            const int columnBusIndex = stateVariableIndices.voltageBusIndices[column];

            jacobian.values[numberOfAngleVariables + row][numberOfAngleVariables + column] =
                calculateLElement(
                    rowBusIndex,
                    columnBusIndex,
                    voltages,
                    angles,
                    yBus,
                    calculatedPowers);
        }
    }

    return jacobian;
}

double PowerFlowSolver::calculateHElement(
    int rowBusIndex,
    int columnBusIndex,
    const std::vector<double>& voltages,
    const std::vector<double>& angles,
    const YBusBuilder::ComplexMatrix& yBus,
    const std::vector<CalculatedPower>& calculatedPowers) const
{
    const double vi = voltages[rowBusIndex];

    if (rowBusIndex == columnBusIndex)
    {
        const double bii = yBus[rowBusIndex][rowBusIndex].imag();

        return -calculatedPowers[rowBusIndex].q - bii * vi * vi;
    }

    const double vj = voltages[columnBusIndex];
    const double gij = yBus[rowBusIndex][columnBusIndex].real();
    const double bij = yBus[rowBusIndex][columnBusIndex].imag();

    const double angleDifference = angles[rowBusIndex] - angles[columnBusIndex];

    return vi * vj *
        (gij * std::sin(angleDifference) - bij * std::cos(angleDifference));
}

double PowerFlowSolver::calculateNElement(
    int rowBusIndex,
    int columnBusIndex,
    const std::vector<double>& voltages,
    const std::vector<double>& angles,
    const YBusBuilder::ComplexMatrix& yBus,
    const std::vector<CalculatedPower>& calculatedPowers) const
{
    const double vi = voltages[rowBusIndex];

    if (rowBusIndex == columnBusIndex)
    {
        const double gii = yBus[rowBusIndex][rowBusIndex].real();

        return calculatedPowers[rowBusIndex].p / vi + gii * vi;
    }

    const double gij = yBus[rowBusIndex][columnBusIndex].real();
    const double bij = yBus[rowBusIndex][columnBusIndex].imag();

    const double angleDifference = angles[rowBusIndex] - angles[columnBusIndex];

    return vi *
        (gij * std::cos(angleDifference) + bij * std::sin(angleDifference));
}

double PowerFlowSolver::calculateMElement(
    int rowBusIndex,
    int columnBusIndex,
    const std::vector<double>& voltages,
    const std::vector<double>& angles,
    const YBusBuilder::ComplexMatrix& yBus,
    const std::vector<CalculatedPower>& calculatedPowers) const
{
    const double vi = voltages[rowBusIndex];

    if (rowBusIndex == columnBusIndex)
    {
        const double gii = yBus[rowBusIndex][rowBusIndex].real();

        return calculatedPowers[rowBusIndex].p - gii * vi * vi;
    }

    const double vj = voltages[columnBusIndex];
    const double gij = yBus[rowBusIndex][columnBusIndex].real();
    const double bij = yBus[rowBusIndex][columnBusIndex].imag();

    const double angleDifference = angles[rowBusIndex] - angles[columnBusIndex];

    return -vi * vj *
        (gij * std::cos(angleDifference) + bij * std::sin(angleDifference));
}

double PowerFlowSolver::calculateLElement(
    int rowBusIndex,
    int columnBusIndex,
    const std::vector<double>& voltages,
    const std::vector<double>& angles,
    const YBusBuilder::ComplexMatrix& yBus,
    const std::vector<CalculatedPower>& calculatedPowers) const
{
    const double vi = voltages[rowBusIndex];

    if (rowBusIndex == columnBusIndex)
    {
        const double bii = yBus[rowBusIndex][rowBusIndex].imag();

        return calculatedPowers[rowBusIndex].q / vi - bii * vi;
    }

    const double gij = yBus[rowBusIndex][columnBusIndex].real();
    const double bij = yBus[rowBusIndex][columnBusIndex].imag();

    const double angleDifference = angles[rowBusIndex] - angles[columnBusIndex];

    return vi *
        (gij * std::sin(angleDifference) - bij * std::cos(angleDifference));
}

std::vector<double> PowerFlowSolver::solveLinearSystemWithNatIdDense(
    const JacobianMatrix& jacobian,
    const std::vector<double>& rightHandSide) const
{
    const int n = static_cast<int>(rightHandSide.size());

    dense::DblMatrix matrix(n, n);
    dense::DblMatrix vectorB(n, 1);

    auto matrixManipulator = matrix.getManipulator();
    auto vectorManipulator = vectorB.getColumnManipulator();

    for (int row = 0; row < n; ++row)
    {
        for (int column = 0; column < n; ++column)
        {
            matrixManipulator(row, column) = jacobian.values[row][column];
        }

        vectorManipulator(row) = rightHandSide[row];
    }

    std::cout << std::endl;
    std::cout << "natID dense Jacobian je formiran." << std::endl;

    bool solveOK = matrix.solve(vectorB);

    if (!solveOK)
    {
        std::cout << "Greska: natID dense solver nije uspio rijesiti sistem." << std::endl;

        return std::vector<double>(n, 0.0);
    }

    std::cout << "natID dense solver je rijesio sistem J * dx = mismatch." << std::endl;

    std::vector<double> solution(n, 0.0);

    auto solutionManipulator = vectorB.getColumnManipulator();

    for (int i = 0; i < n; ++i)
    {
        solution[i] = solutionManipulator(i);
    }

    return solution;
}

void PowerFlowSolver::applyCorrection(
    std::vector<double>& voltages,
    std::vector<double>& angles,
    const StateVariableIndices& stateVariableIndices,
    const std::vector<double>& correctionVector) const
{
    int correctionIndex = 0;

    for (const auto busIndex : stateVariableIndices.angleBusIndices)
    {
        angles[busIndex] += correctionVector[correctionIndex];
        correctionIndex++;
    }

    for (const auto busIndex : stateVariableIndices.voltageBusIndices)
    {
        voltages[busIndex] += correctionVector[correctionIndex];
        correctionIndex++;
    }
}

std::complex<double> PowerFlowSolver::buildComplexVoltage(
    double voltageMagnitude,
    double angle) const
{
    return std::polar(voltageMagnitude, angle);
}

void PowerFlowSolver::printBranchPowerFlows(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches,
    const std::vector<double>& voltages,
    const std::vector<double>& angles) const
{
    std::cout << std::endl;
    std::cout << "================ TOKOVI SNAGA PO GRANAMA ================" << std::endl;

    for (const auto& branch : branches)
    {
        const int fromIndex = branch.from - 1;
        const int toIndex = branch.to - 1;

        const auto vi = buildComplexVoltage(
            voltages[fromIndex],
            angles[fromIndex]);

        const auto vj = buildComplexVoltage(
            voltages[toIndex],
            angles[toIndex]);

        const std::complex<double> z(branch.r, branch.x);
        const std::complex<double> y = 1.0 / z;
        const std::complex<double> yShunt(0.0, branch.b / 2.0);

        const auto currentFromTo = (vi - vj) * y + vi * yShunt;
        const auto currentToFrom = (vj - vi) * y + vj * yShunt;

        const auto sFromTo = vi * std::conj(currentFromTo);
        const auto sToFrom = vj * std::conj(currentToFrom);

        const auto sLoss = sFromTo + sToFrom;

        std::cout << std::endl;
        std::cout << "Branch " << branch.from << " - " << branch.to << std::endl;

        std::cout << "S" << branch.from << branch.to
            << " = P" << branch.from << branch.to
            << " + jQ" << branch.from << branch.to
            << " = " << sFromTo.real()
            << " + j" << sFromTo.imag()
            << std::endl;

        std::cout << "S" << branch.to << branch.from
            << " = P" << branch.to << branch.from
            << " + jQ" << branch.to << branch.from
            << " = " << sToFrom.real()
            << " + j" << sToFrom.imag()
            << std::endl;

        std::cout << "Gubici na grani " << branch.from << " - " << branch.to
            << ": Ploss=" << sLoss.real()
            << " Qloss=" << sLoss.imag()
            << std::endl;
    }
}