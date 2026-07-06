
#include "PowerFlowSolver.h"

#include "Bus.h"
#include "Branch.h"
#include "YBusBuilder.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <iostream>
#include <string>

namespace
{
    double getColumnValue(
        const dense::DblMatrix& columnMatrix,
        int index)
    {
        auto manipulator =
            columnMatrix.getColumnManipulator();

        return manipulator(index);
    }

    void setColumnValue(
        dense::DblMatrix& columnMatrix,
        int index,
        double value)
    {
        auto manipulator =
            columnMatrix.getColumnManipulator();

        manipulator(index) = value;
    }

    std::string busTypeToString(
        BusType busType)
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
    return solve(
        buses,
        branches,
        PowerFlowSettings());
}

PowerFlowResult PowerFlowSolver::solve(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches,
    const PowerFlowSettings& settings)
{
    YBusBuilder::YBusData yBusData(
        static_cast<int>(buses.size()));

    YBusBuilder::buildYBus(
        buses,
        branches,
        yBusData);

    return solve(
        buses,
        branches,
        settings,
        yBusData);
}

PowerFlowResult PowerFlowSolver::solve(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches,
    const PowerFlowSettings& settings,
    YBusBuilder::YBusData& yBusData)
{
    PowerFlowResult result;

    const int maxIterations =
        std::max(1, settings.maxIterations);

    const double tolerance =
        std::max(1e-15, settings.tolerance);

    std::vector<Bus> workingBuses =
        buses;

    result.toleranceUsed = tolerance;
    result.maxIterationsUsed = maxIterations;

    result.initializeStateVectors(
        static_cast<int>(workingBuses.size()));

    result.mismatchHistory.reserve(maxIterations);

    for (int i = 0;
        i < result.numberOfBuses;
        ++i)
    {
        result.setVoltage(
            i,
            workingBuses[i].voltage);

        result.setAngle(
            i,
            workingBuses[i].angle);
    }

    std::cout << std::endl;
    std::cout
        << "PowerFlowSolver: inicijalizacija uspjesna."
        << std::endl;

    std::cout
        << "Broj cvorova u solveru: "
        << workingBuses.size()
        << std::endl;

    std::cout
        << "Broj grana u solveru: "
        << branches.size()
        << std::endl;

    std::cout << std::endl;
    std::cout
        << "================ NEWTON-RAPHSON ITERACIJE ================"
        << std::endl;

    for (int iteration = 0;
        iteration < maxIterations;
        ++iteration)
    {
        CalculatedPowerData calculatedPowers;
        calculatedPowers.initialize(
            static_cast<int>(workingBuses.size()));

        for (int i = 0;
            i < static_cast<int>(workingBuses.size());
            ++i)
        {
            const CalculatedPower calculatedPower =
                calculatePowerAtBus(
                    i,
                    result.voltages,
                    result.angles,
                    yBusData);

            calculatedPowers.setP(
                i,
                calculatedPower.p);

            calculatedPowers.setQ(
                i,
                calculatedPower.q);
        }

        const bool pvBusChangedToPq =
            updateReactivePowerForPvBuses(
                workingBuses,
                calculatedPowers,
                result.reactivePowerLimitEvents);

        if (pvBusChangedToPq)
        {
            std::cout
                << "PV -> PQ prelaz zbog Q granice. "
                << "Newton-Raphson sistem je prosiren."
                << std::endl;
        }

        const auto stateVariableIndices =
            buildStateVariableIndices(
                workingBuses);

        const int numberOfUnknowns =
            calculateNumberOfUnknowns(
                stateVariableIndices);

        PowerMismatchData mismatches;
        mismatches.initialize(
            static_cast<int>(workingBuses.size()));

        for (int i = 0;
            i < static_cast<int>(workingBuses.size());
            ++i)
        {
            CalculatedPower calculatedPower;
            calculatedPower.p =
                calculatedPowers.getP(i);
            calculatedPower.q =
                calculatedPowers.getQ(i);

            const PowerMismatch mismatch =
                calculateMismatch(
                    workingBuses[i],
                    calculatedPower);

            mismatches.setDeltaP(
                i,
                mismatch.deltaP);

            mismatches.setDeltaQ(
                i,
                mismatch.deltaQ);
        }

        dense::DblMatrix mismatchVector(
            numberOfUnknowns,
            1);

        result.maxMismatch =
            fillMismatchVectorWithNatIdDense(
                workingBuses,
                mismatches,
                mismatchVector);

        result.iterations =
            iteration + 1;

        result.mismatchHistory.push_back(
            result.maxMismatch);

        std::cout
            << "Iteracija "
            << result.iterations
            << ": Max mismatch = "
            << result.maxMismatch
            << std::endl;

        if (result.maxMismatch < tolerance)
        {
            result.converged = true;

            std::cout << std::endl;
            std::cout
                << "Newton-Raphson je konvergirao."
                << std::endl;

            std::cout
                << "Broj iteracija: "
                << result.iterations
                << std::endl;

            break;
        }

        dense::DblMatrix jacobian(
            numberOfUnknowns,
            numberOfUnknowns);

        fillJacobianWithNatIdDense(
            jacobian,
            result.voltages,
            result.angles,
            yBusData,
            calculatedPowers,
            stateVariableIndices);

        std::cout
            << "natID dense Jacobian je direktno formiran."
            << std::endl;

        auto correctionVector =
            solveLinearSystemWithNatIdDense(
                jacobian,
                mismatchVector,
                numberOfUnknowns);

        applyCorrection(
            result.voltages,
            result.angles,
            stateVariableIndices,
            correctionVector);
    }

    if (!result.converged)
    {
        std::cout << std::endl;
        std::cout
            << "Newton-Raphson nije konvergirao u zadatom broju iteracija."
            << std::endl;
    }

    result.finalBuses =
        workingBuses;

    result.busPowers =
        calculateBusPowerResults(
            workingBuses,
            result.voltages,
            result.angles,
            yBusData);

    result.branchFlows =
        calculateBranchPowerFlows(
            branches,
            result.voltages,
            result.angles);

    printBusPowerResults(
        result.busPowers);

    printBranchPowerFlows(
        result.branchFlows);

    return result;
}
double PowerFlowSolver::calculateNetP(
    const Bus& bus) const
{
    return bus.pg - bus.pl;
}

double PowerFlowSolver::calculateNetQ(
    const Bus& bus) const
{
    return bus.qg - bus.ql;
}

CalculatedPower PowerFlowSolver::calculatePowerAtBus(
    int busIndex,
    const dense::DblMatrix& voltages,
    const dense::DblMatrix& angles,
    YBusBuilder::YBusData& yBusData) const
{
    CalculatedPower power;

    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    const int numberOfBuses =
        yBusData.numberOfBuses;

    const double vi =
        getColumnValue(voltages, busIndex);

    const double angleI =
        getColumnValue(angles, busIndex);

    for (int j = 0;
        j < numberOfBuses;
        ++j)
    {
        const double vj =
            getColumnValue(voltages, j);

        const double angleJ =
            getColumnValue(angles, j);

        const double gij =
            gManipulator(busIndex, j);

        const double bij =
            bManipulator(busIndex, j);

        const double angleDifference =
            angleI - angleJ;

        power.p +=
            vi * vj *
            (
                gij * std::cos(angleDifference)
                + bij * std::sin(angleDifference)
                );

        power.q +=
            vi * vj *
            (
                gij * std::sin(angleDifference)
                - bij * std::cos(angleDifference)
                );
    }

    return power;
}

PowerMismatch PowerFlowSolver::calculateMismatch(
    const Bus& bus,
    const CalculatedPower& calculatedPower) const
{
    PowerMismatch mismatch;

    mismatch.deltaP =
        calculateNetP(bus) - calculatedPower.p;

    // Za aktivni PV cvor Q nije jednacina odstupanja.
    // Ako PV dostigne Q granicu, prelazi u PQ i ova jednacina se ukljucuje.
    if (bus.type == BusType::PV)
    {
        mismatch.deltaQ = 0.0;
    }
    else
    {
        mismatch.deltaQ =
            calculateNetQ(bus) - calculatedPower.q;
    }

    return mismatch;
}

bool PowerFlowSolver::updateReactivePowerForPvBuses(
    std::vector<Bus>& buses,
    const CalculatedPowerData& calculatedPowers,
    std::vector<ReactivePowerLimitEvent>& events) const
{
    bool busTypeChanged = false;

    for (int i = 0;
        i < static_cast<int>(buses.size());
        ++i)
    {
        Bus& bus =
            buses[i];

        if (bus.type != BusType::PV)
        {
            continue;
        }

        // Qcalc je neto injekcija: Qcalc = Qg - Ql.
        const double requiredQg =
            calculatedPowers.getQ(i)
            + bus.ql;

        bus.qg = requiredQg;

        if (!bus.hasReactivePowerLimits)
        {
            continue;
        }

        bool upperLimitReached = false;
        double appliedQg = requiredQg;

        if (requiredQg > bus.qMax)
        {
            upperLimitReached = true;
            appliedQg = bus.qMax;
        }
        else if (requiredQg < bus.qMin)
        {
            upperLimitReached = false;
            appliedQg = bus.qMin;
        }
        else
        {
            continue;
        }

        bus.qg = appliedQg;
        bus.type = BusType::PQ;
        busTypeChanged = true;

        ReactivePowerLimitEvent event;
        event.busId = bus.id;
        event.requiredQg = requiredQg;
        event.appliedQg = appliedQg;
        event.upperLimitReached = upperLimitReached;

        events.push_back(event);

        std::cout
            << "Cvor "
            << bus.id
            << " prelazi PV -> PQ: trazeno Qg="
            << requiredQg
            << ", primijenjeno Qg="
            << appliedQg
            << std::endl;
    }

    return busTypeChanged;
}

StateVariableIndices PowerFlowSolver::buildStateVariableIndices(
    const std::vector<Bus>& buses) const
{
    StateVariableIndices indices;

    for (int i = 0;
        i < static_cast<int>(buses.size());
        ++i)
    {
        if (buses[i].type == BusType::PV ||
            buses[i].type == BusType::PQ)
        {
            indices.angleBusIndices.push_back(i);
        }
    }

    for (int i = 0;
        i < static_cast<int>(buses.size());
        ++i)
    {
        if (buses[i].type == BusType::PQ)
        {
            indices.voltageBusIndices.push_back(i);
        }
    }

    return indices;
}

int PowerFlowSolver::calculateNumberOfUnknowns(
    const StateVariableIndices& stateVariableIndices) const
{
    return static_cast<int>(
        stateVariableIndices.angleBusIndices.size()
        + stateVariableIndices.voltageBusIndices.size());
}

double PowerFlowSolver::fillMismatchVectorWithNatIdDense(
    const std::vector<Bus>& buses,
    const PowerMismatchData& mismatches,
    dense::DblMatrix& mismatchVector) const
{
    auto mismatchManipulator =
        mismatchVector.getColumnManipulator();

    int row = 0;
    double maxMismatch = 0.0;

    for (int i = 0;
        i < static_cast<int>(buses.size());
        ++i)
    {
        if (buses[i].type == BusType::PV ||
            buses[i].type == BusType::PQ)
        {
            mismatchManipulator(row) =
                mismatches.getDeltaP(i);

            maxMismatch =
                std::max(
                    maxMismatch,
                    std::abs(mismatches.getDeltaP(i)));

            row++;
        }
    }

    for (int i = 0;
        i < static_cast<int>(buses.size());
        ++i)
    {
        if (buses[i].type == BusType::PQ)
        {
            mismatchManipulator(row) =
                mismatches.getDeltaQ(i);

            maxMismatch =
                std::max(
                    maxMismatch,
                    std::abs(mismatches.getDeltaQ(i)));

            row++;
        }
    }

    return maxMismatch;
}

void PowerFlowSolver::fillJacobianWithNatIdDense(
    dense::DblMatrix& jacobian,
    const dense::DblMatrix& voltages,
    const dense::DblMatrix& angles,
    YBusBuilder::YBusData& yBusData,
    const CalculatedPowerData& calculatedPowers,
    const StateVariableIndices& stateVariableIndices) const
{
    auto jacobianManipulator =
        jacobian.getManipulator();

    const int numberOfAngleVariables =
        static_cast<int>(
            stateVariableIndices.angleBusIndices.size());

    const int numberOfVoltageVariables =
        static_cast<int>(
            stateVariableIndices.voltageBusIndices.size());

    for (int row = 0;
        row < numberOfAngleVariables;
        ++row)
    {
        const int rowBusIndex =
            stateVariableIndices.angleBusIndices[row];

        for (int column = 0;
            column < numberOfAngleVariables;
            ++column)
        {
            const int columnBusIndex =
                stateVariableIndices.angleBusIndices[column];

            jacobianManipulator(row, column) =
                calculateHElement(
                    rowBusIndex,
                    columnBusIndex,
                    voltages,
                    angles,
                    yBusData,
                    calculatedPowers);
        }
    }

    for (int row = 0;
        row < numberOfAngleVariables;
        ++row)
    {
        const int rowBusIndex =
            stateVariableIndices.angleBusIndices[row];

        for (int column = 0;
            column < numberOfVoltageVariables;
            ++column)
        {
            const int columnBusIndex =
                stateVariableIndices.voltageBusIndices[column];

            jacobianManipulator(
                row,
                numberOfAngleVariables + column) =
                calculateNElement(
                    rowBusIndex,
                    columnBusIndex,
                    voltages,
                    angles,
                    yBusData,
                    calculatedPowers);
        }
    }

    for (int row = 0;
        row < numberOfVoltageVariables;
        ++row)
    {
        const int rowBusIndex =
            stateVariableIndices.voltageBusIndices[row];

        for (int column = 0;
            column < numberOfAngleVariables;
            ++column)
        {
            const int columnBusIndex =
                stateVariableIndices.angleBusIndices[column];

            jacobianManipulator(
                numberOfAngleVariables + row,
                column) =
                calculateMElement(
                    rowBusIndex,
                    columnBusIndex,
                    voltages,
                    angles,
                    yBusData,
                    calculatedPowers);
        }
    }

    for (int row = 0;
        row < numberOfVoltageVariables;
        ++row)
    {
        const int rowBusIndex =
            stateVariableIndices.voltageBusIndices[row];

        for (int column = 0;
            column < numberOfVoltageVariables;
            ++column)
        {
            const int columnBusIndex =
                stateVariableIndices.voltageBusIndices[column];

            jacobianManipulator(
                numberOfAngleVariables + row,
                numberOfAngleVariables + column) =
                calculateLElement(
                    rowBusIndex,
                    columnBusIndex,
                    voltages,
                    angles,
                    yBusData,
                    calculatedPowers);
        }
    }
}

double PowerFlowSolver::calculateHElement(
    int rowBusIndex,
    int columnBusIndex,
    const dense::DblMatrix& voltages,
    const dense::DblMatrix& angles,
    YBusBuilder::YBusData& yBusData,
    const CalculatedPowerData& calculatedPowers) const
{
    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    const double vi =
        getColumnValue(voltages, rowBusIndex);

    if (rowBusIndex == columnBusIndex)
    {
        const double bii =
            bManipulator(
                rowBusIndex,
                rowBusIndex);

        return -calculatedPowers.getQ(rowBusIndex)
            - bii * vi * vi;
    }

    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    const double vj =
        getColumnValue(voltages, columnBusIndex);

    const double gij =
        gManipulator(
            rowBusIndex,
            columnBusIndex);

    const double bij =
        bManipulator(
            rowBusIndex,
            columnBusIndex);

    const double angleDifference =
        getColumnValue(angles, rowBusIndex)
        - getColumnValue(angles, columnBusIndex);

    return vi * vj *
        (
            gij * std::sin(angleDifference)
            - bij * std::cos(angleDifference)
            );
}

double PowerFlowSolver::calculateNElement(
    int rowBusIndex,
    int columnBusIndex,
    const dense::DblMatrix& voltages,
    const dense::DblMatrix& angles,
    YBusBuilder::YBusData& yBusData,
    const CalculatedPowerData& calculatedPowers) const
{
    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    const double vi =
        getColumnValue(voltages, rowBusIndex);

    if (rowBusIndex == columnBusIndex)
    {
        const double gii =
            gManipulator(
                rowBusIndex,
                rowBusIndex);

        return calculatedPowers.getP(rowBusIndex) / vi
            + gii * vi;
    }

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    const double gij =
        gManipulator(
            rowBusIndex,
            columnBusIndex);

    const double bij =
        bManipulator(
            rowBusIndex,
            columnBusIndex);

    const double angleDifference =
        getColumnValue(angles, rowBusIndex)
        - getColumnValue(angles, columnBusIndex);

    return vi *
        (
            gij * std::cos(angleDifference)
            + bij * std::sin(angleDifference)
            );
}

double PowerFlowSolver::calculateMElement(
    int rowBusIndex,
    int columnBusIndex,
    const dense::DblMatrix& voltages,
    const dense::DblMatrix& angles,
    YBusBuilder::YBusData& yBusData,
    const CalculatedPowerData& calculatedPowers) const
{
    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    const double vi =
        getColumnValue(voltages, rowBusIndex);

    if (rowBusIndex == columnBusIndex)
    {
        const double gii =
            gManipulator(
                rowBusIndex,
                rowBusIndex);

        return calculatedPowers.getP(rowBusIndex)
            - gii * vi * vi;
    }

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    const double vj =
        getColumnValue(voltages, columnBusIndex);

    const double gij =
        gManipulator(
            rowBusIndex,
            columnBusIndex);

    const double bij =
        bManipulator(
            rowBusIndex,
            columnBusIndex);

    const double angleDifference =
        getColumnValue(angles, rowBusIndex)
        - getColumnValue(angles, columnBusIndex);

    return -vi * vj *
        (
            gij * std::cos(angleDifference)
            + bij * std::sin(angleDifference)
            );
}

double PowerFlowSolver::calculateLElement(
    int rowBusIndex,
    int columnBusIndex,
    const dense::DblMatrix& voltages,
    const dense::DblMatrix& angles,
    YBusBuilder::YBusData& yBusData,
    const CalculatedPowerData& calculatedPowers) const
{
    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    const double vi =
        getColumnValue(voltages, rowBusIndex);

    if (rowBusIndex == columnBusIndex)
    {
        const double bii =
            bManipulator(
                rowBusIndex,
                rowBusIndex);

        return calculatedPowers.getQ(rowBusIndex) / vi
            - bii * vi;
    }

    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    const double gij =
        gManipulator(
            rowBusIndex,
            columnBusIndex);

    const double bij =
        bManipulator(
            rowBusIndex,
            columnBusIndex);

    const double angleDifference =
        getColumnValue(angles, rowBusIndex)
        - getColumnValue(angles, columnBusIndex);

    return vi *
        (
            gij * std::sin(angleDifference)
            - bij * std::cos(angleDifference)
            );
}

dense::DblMatrix PowerFlowSolver::solveLinearSystemWithNatIdDense(
    dense::DblMatrix& jacobian,
    dense::DblMatrix& mismatchVector,
    int numberOfUnknowns) const
{
    const bool solveOK =
        jacobian.solve(mismatchVector);

    if (!solveOK)
    {
        std::cout
            << "Greska: natID dense solver nije uspio rijesiti sistem."
            << std::endl;

        dense::DblMatrix zeroCorrection(
            numberOfUnknowns,
            1);

        auto zeroManipulator =
            zeroCorrection.getColumnManipulator();

        for (int i = 0;
            i < numberOfUnknowns;
            ++i)
        {
            zeroManipulator(i) = 0.0;
        }

        return zeroCorrection;
    }

    std::cout
        << "natID dense solver je rijesio sistem J * dx = mismatch."
        << std::endl;

    return mismatchVector;
}

void PowerFlowSolver::applyCorrection(
    dense::DblMatrix& voltages,
    dense::DblMatrix& angles,
    const StateVariableIndices& stateVariableIndices,
    dense::DblMatrix& correctionVector) const
{
    auto correctionManipulator =
        correctionVector.getColumnManipulator();

    int correctionIndex = 0;

    for (const auto busIndex :
        stateVariableIndices.angleBusIndices)
    {
        setColumnValue(
            angles,
            busIndex,
            getColumnValue(angles, busIndex)
            + correctionManipulator(correctionIndex));

        correctionIndex++;
    }

    for (const auto busIndex :
        stateVariableIndices.voltageBusIndices)
    {
        setColumnValue(
            voltages,
            busIndex,
            getColumnValue(voltages, busIndex)
            + correctionManipulator(correctionIndex));

        correctionIndex++;
    }
}

std::vector<BusPowerResult>
PowerFlowSolver::calculateBusPowerResults(
    const std::vector<Bus>& buses,
    const dense::DblMatrix& voltages,
    const dense::DblMatrix& angles,
    YBusBuilder::YBusData& yBusData) const
{
    std::vector<BusPowerResult> results;
    results.reserve(buses.size());

    for (int i = 0;
        i < static_cast<int>(buses.size());
        ++i)
    {
        const auto calculatedPower =
            calculatePowerAtBus(
                i,
                voltages,
                angles,
                yBusData);

        const auto mismatch =
            calculateMismatch(
                buses[i],
                calculatedPower);

        BusPowerResult result;

        result.busId = buses[i].id;
        result.busType = buses[i].type;

        result.pCalc = calculatedPower.p;
        result.qCalc = calculatedPower.q;

        result.pNet = calculateNetP(buses[i]);

        // Kod PV cvorova qg je tokom iteracija azuriran na
        // vrijednost potrebnu za odrzavanje zadanog modula napona.
        result.qNet = calculateNetQ(buses[i]);
        result.qGeneration = buses[i].qg;

        result.hasReactivePowerLimits =
            buses[i].hasReactivePowerLimits;

        result.qMin = buses[i].qMin;
        result.qMax = buses[i].qMax;

        result.deltaP = mismatch.deltaP;
        result.deltaQ = mismatch.deltaQ;

        results.push_back(result);
    }

    return results;
}

std::vector<BranchPowerFlowResult>
PowerFlowSolver::calculateBranchPowerFlows(
    const std::vector<Branch>& branches,
    const dense::DblMatrix& voltages,
    const dense::DblMatrix& angles) const
{
    constexpr double pi =
        3.14159265358979323846;

    std::vector<BranchPowerFlowResult> results;
    results.reserve(branches.size());

    for (const auto& branch : branches)
    {
        const int fromIndex =
            branch.from - 1;

        const int toIndex =
            branch.to - 1;

        const auto voltageFrom =
            buildComplexVoltage(
                getColumnValue(voltages, fromIndex),
                getColumnValue(angles, fromIndex));

        const auto voltageTo =
            buildComplexVoltage(
                getColumnValue(voltages, toIndex),
                getColumnValue(angles, toIndex));

        const std::complex<double> impedance(
            branch.r,
            branch.x);

        const std::complex<double> seriesAdmittance =
            1.0 / impedance;

        const std::complex<double> shuntAdmittance(
            0.0,
            branch.b / 2.0);

        const double phaseShiftRadians =
            branch.phaseShiftDegrees
            * pi
            / 180.0;

        const std::complex<double> complexTap =
            std::polar(
                branch.tapMagnitude,
                phaseShiftRadians);

        const double tapMagnitudeSquared =
            std::norm(complexTap);

        /*
            Transformator je na "from" strani grane.

            If = Yff * Vf + Yft * Vt
            It = Ytf * Vf + Ytt * Vt
        */
        const std::complex<double> yFromFrom =
            (seriesAdmittance + shuntAdmittance)
            / tapMagnitudeSquared;

        const std::complex<double> yFromTo =
            -seriesAdmittance
            / std::conj(complexTap);

        const std::complex<double> yToFrom =
            -seriesAdmittance
            / complexTap;

        const std::complex<double> yToTo =
            seriesAdmittance
            + shuntAdmittance;

        const std::complex<double> currentFromTo =
            yFromFrom * voltageFrom
            + yFromTo * voltageTo;

        const std::complex<double> currentToFrom =
            yToFrom * voltageFrom
            + yToTo * voltageTo;

        const std::complex<double> powerFromTo =
            voltageFrom
            * std::conj(currentFromTo);

        const std::complex<double> powerToFrom =
            voltageTo
            * std::conj(currentToFrom);

        const std::complex<double> powerLoss =
            powerFromTo
            + powerToFrom;

        BranchPowerFlowResult result;

        result.from = branch.from;
        result.to = branch.to;

        result.pFromTo = powerFromTo.real();
        result.qFromTo = powerFromTo.imag();

        result.pToFrom = powerToFrom.real();
        result.qToFrom = powerToFrom.imag();

        result.pLoss = powerLoss.real();
        result.qLoss = powerLoss.imag();

        results.push_back(result);
    }

    return results;
}

void PowerFlowSolver::printBusPowerResults(
    const std::vector<BusPowerResult>& busPowers) const
{
    std::cout << std::endl;
    std::cout
        << "================ KONACNE SNAGE PO CVOROVIMA ================"
        << std::endl;

    for (const auto& busPower : busPowers)
    {
        std::cout
            << "Bus "
            << busPower.busId
            << " type="
            << busTypeToString(busPower.busType)
            << " Pcalc="
            << busPower.pCalc
            << " Qcalc="
            << busPower.qCalc
            << " Pnet="
            << busPower.pNet
            << " Qnet="
            << busPower.qNet
            << " dP="
            << busPower.deltaP
            << " dQ="
            << busPower.deltaQ
            << std::endl;
    }
}

void PowerFlowSolver::printBranchPowerFlows(
    const std::vector<BranchPowerFlowResult>& branchFlows) const
{
    std::cout << std::endl;
    std::cout
        << "================ TOKOVI SNAGA PO GRANAMA ================"
        << std::endl;

    for (const auto& branchFlow : branchFlows)
    {
        std::cout << std::endl;

        std::cout
            << "Branch "
            << branchFlow.from
            << " - "
            << branchFlow.to
            << std::endl;
        std::cout
            << "S"
            << branchFlow.from
            << branchFlow.to
            << " = "
            << branchFlow.pFromTo
            << " + j"
            << branchFlow.qFromTo
            << std::endl;

        std::cout
            << "S"
            << branchFlow.to
            << branchFlow.from
            << " = "
            << branchFlow.pToFrom
            << " + j"
            << branchFlow.qToFrom
            << std::endl;

        std::cout
            << "Gubici na grani "
            << branchFlow.from
            << " - "
            << branchFlow.to
            << ": Ploss="
            << branchFlow.pLoss
            << " Qloss="
            << branchFlow.qLoss
            << std::endl;
    }
}

std::complex<double> PowerFlowSolver::buildComplexVoltage(
    double voltageMagnitude,
    double angle) const
{
    return std::polar(
        voltageMagnitude,
        angle);
}