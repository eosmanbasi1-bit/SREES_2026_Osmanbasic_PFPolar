#pragma once

#include "Bus.h"
#include "Branch.h"
#include "YBusBuilder.h"

#include <complex>
#include <vector>

#include <dense/Matrix.h>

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
        dense::DblMatrix& jacobian,
        dense::DblMatrix& mismatchVector,
        int numberOfUnknowns) const;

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