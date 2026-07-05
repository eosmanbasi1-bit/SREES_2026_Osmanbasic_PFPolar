#pragma once

#include "Bus.h"
#include "Branch.h"
#include "YBusBuilder.h"
#include "PowerFlowSettings.h"

#include <complex>
#include <vector>

#include <dense/Matrix.h>

struct BusPowerResult
{
    int busId = 0;
    BusType busType = BusType::PQ;

    double pCalc = 0.0;
    double qCalc = 0.0;

    double pNet = 0.0;
    double qNet = 0.0;

    double qGeneration = 0.0;
    bool hasReactivePowerLimits = false;
    double qMin = 0.0;
    double qMax = 0.0;

    double deltaP = 0.0;
    double deltaQ = 0.0;
};

struct BranchPowerFlowResult
{
    int from = 0;
    int to = 0;

    double pFromTo = 0.0;
    double qFromTo = 0.0;

    double pToFrom = 0.0;
    double qToFrom = 0.0;

    double pLoss = 0.0;
    double qLoss = 0.0;
};

struct ReactivePowerLimitEvent
{
    int busId = 0;

    double requiredQg = 0.0;
    double appliedQg = 0.0;

    bool upperLimitReached = false;
};

struct PowerFlowResult
{
    bool converged = false;
    int iterations = 0;
    double maxMismatch = 0.0;

    std::vector<double> mismatchHistory;

    double toleranceUsed = 1e-6;
    int maxIterationsUsed = 20;

    std::vector<double> voltages;
    std::vector<double> angles;

    // Konacni tipovi cvorova nakon eventualnog PV -> PQ prelaza.
    std::vector<Bus> finalBuses;

    std::vector<ReactivePowerLimitEvent> reactivePowerLimitEvents;
    std::vector<BusPowerResult> busPowers;
    std::vector<BranchPowerFlowResult> branchFlows;
};

struct CalculatedPower
{
    double p = 0.0;
    double q = 0.0;
};

struct PowerMismatch
{
    double deltaP = 0.0;
    double deltaQ = 0.0;
};

struct StateVariableIndices
{
    std::vector<int> angleBusIndices;
    std::vector<int> voltageBusIndices;
};

class PowerFlowSolver
{
public:
    PowerFlowResult solve(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches);

    PowerFlowResult solve(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowSettings& settings);

    PowerFlowResult solve(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowSettings& settings,
        YBusBuilder::YBusData& yBusData);

private:
    double calculateNetP(
        const Bus& bus) const;

    double calculateNetQ(
        const Bus& bus) const;

    CalculatedPower calculatePowerAtBus(
        int busIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        YBusBuilder::YBusData& yBusData) const;

    PowerMismatch calculateMismatch(
        const Bus& bus,
        const CalculatedPower& calculatedPower) const;

    bool updateReactivePowerForPvBuses(
        std::vector<Bus>& buses,
        const std::vector<CalculatedPower>& calculatedPowers,
        std::vector<ReactivePowerLimitEvent>& events) const;

    StateVariableIndices buildStateVariableIndices(
        const std::vector<Bus>& buses) const;

    int calculateNumberOfUnknowns(
        const StateVariableIndices& stateVariableIndices) const;

    double fillMismatchVectorWithNatIdDense(
        const std::vector<Bus>& buses,
        const std::vector<PowerMismatch>& mismatches,
        dense::DblMatrix& mismatchVector) const;

    void fillJacobianWithNatIdDense(
        dense::DblMatrix& jacobian,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        YBusBuilder::YBusData& yBusData,
        const std::vector<CalculatedPower>& calculatedPowers,
        const StateVariableIndices& stateVariableIndices) const;

    double calculateHElement(
        int rowBusIndex,
        int columnBusIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        YBusBuilder::YBusData& yBusData,
        const std::vector<CalculatedPower>& calculatedPowers) const;

    double calculateNElement(
        int rowBusIndex,
        int columnBusIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        YBusBuilder::YBusData& yBusData,
        const std::vector<CalculatedPower>& calculatedPowers) const;

    double calculateMElement(
        int rowBusIndex,
        int columnBusIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        YBusBuilder::YBusData& yBusData,
        const std::vector<CalculatedPower>& calculatedPowers) const;

    double calculateLElement(
        int rowBusIndex,
        int columnBusIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        YBusBuilder::YBusData& yBusData,
        const std::vector<CalculatedPower>& calculatedPowers) const;

    dense::DblMatrix solveLinearSystemWithNatIdDense(
        dense::DblMatrix& jacobian,
        dense::DblMatrix& mismatchVector,
        int numberOfUnknowns) const;

    void applyCorrection(
        std::vector<double>& voltages,
        std::vector<double>& angles,
        const StateVariableIndices& stateVariableIndices,
        dense::DblMatrix& correctionVector) const;

    std::vector<BusPowerResult> calculateBusPowerResults(
        const std::vector<Bus>& buses,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        YBusBuilder::YBusData& yBusData) const;

    std::vector<BranchPowerFlowResult> calculateBranchPowerFlows(
        const std::vector<Branch>& branches,
        const std::vector<double>& voltages,
        const std::vector<double>& angles) const;

    void printBusPowerResults(
        const std::vector<BusPowerResult>& busPowers) const;

    void printBranchPowerFlows(
        const std::vector<BranchPowerFlowResult>& branchFlows) const;

    std::complex<double> buildComplexVoltage(
        double voltageMagnitude,
        double angle) const;
};
