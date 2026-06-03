#pragma once

#include "Bus.h"
#include "Branch.h"
#include "YBusBuilder.h"

#include <complex>
#include <vector>

struct PowerFlowResult
{
    bool converged = false;
    int iterations = 0;
    double maxMismatch = 0.0;

    std::vector<double> voltages;
    std::vector<double> angles;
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

struct JacobianMatrix
{
    std::vector<std::vector<double>> values;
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

    CalculatedPower calculatePowerAtBus(
        int busIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        const YBusBuilder::ComplexMatrix& yBus) const;

    PowerMismatch calculateMismatch(
        const Bus& bus,
        const CalculatedPower& calculatedPower) const;

    std::vector<double> buildMismatchVector(
        const std::vector<Bus>& buses,
        const std::vector<PowerMismatch>& mismatches) const;

    StateVariableIndices buildStateVariableIndices(
        const std::vector<Bus>& buses) const;

    JacobianMatrix buildJacobian(
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        const YBusBuilder::ComplexMatrix& yBus,
        const std::vector<CalculatedPower>& calculatedPowers,
        const StateVariableIndices& stateVariableIndices) const;

    double calculateHElement(
        int rowBusIndex,
        int columnBusIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        const YBusBuilder::ComplexMatrix& yBus,
        const std::vector<CalculatedPower>& calculatedPowers) const;

    double calculateNElement(
        int rowBusIndex,
        int columnBusIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        const YBusBuilder::ComplexMatrix& yBus,
        const std::vector<CalculatedPower>& calculatedPowers) const;

    double calculateMElement(
        int rowBusIndex,
        int columnBusIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        const YBusBuilder::ComplexMatrix& yBus,
        const std::vector<CalculatedPower>& calculatedPowers) const;

    double calculateLElement(
        int rowBusIndex,
        int columnBusIndex,
        const std::vector<double>& voltages,
        const std::vector<double>& angles,
        const YBusBuilder::ComplexMatrix& yBus,
        const std::vector<CalculatedPower>& calculatedPowers) const;

    std::vector<double> solveLinearSystemWithNatIdDense(
        const JacobianMatrix& jacobian,
        const std::vector<double>& rightHandSide) const;

    void applyCorrection(
        std::vector<double>& voltages,
        std::vector<double>& angles,
        const StateVariableIndices& stateVariableIndices,
        const std::vector<double>& correctionVector) const;

    std::complex<double> buildComplexVoltage(
        double voltageMagnitude,
        double angle) const;

    void printBranchPowerFlows(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const std::vector<double>& voltages,
        const std::vector<double>& angles) const;
};