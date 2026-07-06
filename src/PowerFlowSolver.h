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

    int numberOfBuses = 0;

    /*
        NatID dense kolonske matrice dimenzije n x 1:
        - voltages: moduli napona po cvorovima
        - angles: uglovi napona po cvorovima [rad]
    */
    dense::DblMatrix voltages;
    dense::DblMatrix angles;

    void initializeStateVectors(
        int numberOfBusesValue)
    {
        numberOfBuses = numberOfBusesValue;

        voltages.setDimension(
            numberOfBuses,
            1);

        angles.setDimension(
            numberOfBuses,
            1);
    }

    double getVoltage(
        int busIndex) const
    {
        auto manipulator =
            voltages.getColumnManipulator();

        return manipulator(busIndex);
    }

    double getAngle(
        int busIndex) const
    {
        auto manipulator =
            angles.getColumnManipulator();

        return manipulator(busIndex);
    }

    void setVoltage(
        int busIndex,
        double value)
    {
        auto manipulator =
            voltages.getColumnManipulator();

        manipulator(busIndex) = value;
    }

    void setAngle(
        int busIndex,
        double value)
    {
        auto manipulator =
            angles.getColumnManipulator();

        manipulator(busIndex) = value;
    }

    // Konacni tipovi cvorova nakon eventualnog PV -> PQ prelaza.
    std::vector<Bus> finalBuses;

    std::vector<ReactivePowerLimitEvent> reactivePowerLimitEvents;
    std::vector<BusPowerResult> busPowers;
    std::vector<BranchPowerFlowResult> branchFlows;
};

/*
    Izracunate snage po svim cvorovima.

    Pcalc i Qcalc su natID dense kolonske matrice dimenzije n x 1.
    Ne koristi se std::vector<CalculatedPower> u Newton-Raphson iteraciji.
*/
struct CalculatedPowerData
{
    int numberOfBuses = 0;

    dense::DblMatrix p;
    dense::DblMatrix q;

    void initialize(
        int numberOfBusesValue)
    {
        numberOfBuses = numberOfBusesValue;

        p.setDimension(
            numberOfBuses,
            1);

        q.setDimension(
            numberOfBuses,
            1);
    }

    double getP(
        int busIndex) const
    {
        auto manipulator =
            p.getColumnManipulator();

        return manipulator(busIndex);
    }

    double getQ(
        int busIndex) const
    {
        auto manipulator =
            q.getColumnManipulator();

        return manipulator(busIndex);
    }

    void setP(
        int busIndex,
        double value)
    {
        auto manipulator =
            p.getColumnManipulator();

        manipulator(busIndex) = value;
    }

    void setQ(
        int busIndex,
        double value)
    {
        auto manipulator =
            q.getColumnManipulator();

        manipulator(busIndex) = value;
    }
};

/*
    Odstupanja po svim cvorovima.

    DeltaP i deltaQ su natID dense kolonske matrice dimenzije n x 1.
    Zatim se, zavisno od tipa cvora, iz njih formira Newtonov
    mismatchVector dimenzije brojNepoznatih x 1.
*/
struct PowerMismatchData
{
    int numberOfBuses = 0;

    dense::DblMatrix deltaP;
    dense::DblMatrix deltaQ;

    void initialize(
        int numberOfBusesValue)
    {
        numberOfBuses = numberOfBusesValue;

        deltaP.setDimension(
            numberOfBuses,
            1);

        deltaQ.setDimension(
            numberOfBuses,
            1);
    }

    double getDeltaP(
        int busIndex) const
    {
        auto manipulator =
            deltaP.getColumnManipulator();

        return manipulator(busIndex);
    }

    double getDeltaQ(
        int busIndex) const
    {
        auto manipulator =
            deltaQ.getColumnManipulator();

        return manipulator(busIndex);
    }

    void setDeltaP(
        int busIndex,
        double value)
    {
        auto manipulator =
            deltaP.getColumnManipulator();

        manipulator(busIndex) = value;
    }

    void setDeltaQ(
        int busIndex,
        double value)
    {
        auto manipulator =
            deltaQ.getColumnManipulator();

        manipulator(busIndex) = value;
    }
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
        const dense::DblMatrix& voltages,
        const dense::DblMatrix& angles,
        YBusBuilder::YBusData& yBusData) const;

    PowerMismatch calculateMismatch(
        const Bus& bus,
        const CalculatedPower& calculatedPower) const;

    bool updateReactivePowerForPvBuses(
        std::vector<Bus>& buses,
        const CalculatedPowerData& calculatedPowers,
        std::vector<ReactivePowerLimitEvent>& events) const;

    StateVariableIndices buildStateVariableIndices(
        const std::vector<Bus>& buses) const;

    int calculateNumberOfUnknowns(
        const StateVariableIndices& stateVariableIndices) const;

    double fillMismatchVectorWithNatIdDense(
        const std::vector<Bus>& buses,
        const PowerMismatchData& mismatches,
        dense::DblMatrix& mismatchVector) const;

    void fillJacobianWithNatIdDense(
        dense::DblMatrix& jacobian,
        const dense::DblMatrix& voltages,
        const dense::DblMatrix& angles,
        YBusBuilder::YBusData& yBusData,
        const CalculatedPowerData& calculatedPowers,
        const StateVariableIndices& stateVariableIndices) const;

    double calculateHElement(
        int rowBusIndex,
        int columnBusIndex,
        const dense::DblMatrix& voltages,
        const dense::DblMatrix& angles,
        YBusBuilder::YBusData& yBusData,
        const CalculatedPowerData& calculatedPowers) const;

    double calculateNElement(
        int rowBusIndex,
        int columnBusIndex,
        const dense::DblMatrix& voltages,
        const dense::DblMatrix& angles,
        YBusBuilder::YBusData& yBusData,
        const CalculatedPowerData& calculatedPowers) const;

    double calculateMElement(
        int rowBusIndex,
        int columnBusIndex,
        const dense::DblMatrix& voltages,
        const dense::DblMatrix& angles,
        YBusBuilder::YBusData& yBusData,
        const CalculatedPowerData& calculatedPowers) const;

    double calculateLElement(
        int rowBusIndex,
        int columnBusIndex,
        const dense::DblMatrix& voltages,
        const dense::DblMatrix& angles,
        YBusBuilder::YBusData& yBusData,
        const CalculatedPowerData& calculatedPowers) const;

    dense::DblMatrix solveLinearSystemWithNatIdDense(
        dense::DblMatrix& jacobian,
        dense::DblMatrix& mismatchVector,
        int numberOfUnknowns) const;

    void applyCorrection(
        dense::DblMatrix& voltages,
        dense::DblMatrix& angles,
        const StateVariableIndices& stateVariableIndices,
        dense::DblMatrix& correctionVector) const;

    std::vector<BusPowerResult> calculateBusPowerResults(
        const std::vector<Bus>& buses,
        const dense::DblMatrix& voltages,
        const dense::DblMatrix& angles,
        YBusBuilder::YBusData& yBusData) const;

    std::vector<BranchPowerFlowResult> calculateBranchPowerFlows(
        const std::vector<Branch>& branches,
        const dense::DblMatrix& voltages,
        const dense::DblMatrix& angles) const;

    void printBusPowerResults(
        const std::vector<BusPowerResult>& busPowers) const;

    void printBranchPowerFlows(
        const std::vector<BranchPowerFlowResult>& branchFlows) const;

    std::complex<double> buildComplexVoltage(
        double voltageMagnitude,
        double angle) const;
};
