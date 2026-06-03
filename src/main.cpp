#include "Bus.h"
#include "Branch.h"
#include "DataReader.h"
#include "YBusBuilder.h"
#include "PowerFlowSolver.h"

#include <fstream>
#include <iostream>
#include <string>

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

    void exportResultsToTextFile(
        const std::string& fileName,
        const PowerFlowResult& result)
    {
        std::ofstream outFile(fileName);

        if (!outFile.is_open())
        {
            std::cout << "Greska: nije moguce otvoriti fajl za upis rezultata: "
                << fileName << std::endl;

            return;
        }

        outFile << "SREES 2026 - Power Flow in Polar Coordinates" << std::endl;
        outFile << "Rezultati proracuna tokova snaga" << std::endl;
        outFile << std::endl;

        outFile << "Konvergencija: " << result.converged << std::endl;
        outFile << "Broj iteracija: " << result.iterations << std::endl;
        outFile << "Max mismatch: " << result.maxMismatch << std::endl;
        outFile << std::endl;

        outFile << "================ KONACNI NAPONI ================" << std::endl;

        for (int i = 0; i < static_cast<int>(result.voltages.size()); ++i)
        {
            const double angleDegrees =
                result.angles[i] * 180.0 / 3.14159265358979323846;

            outFile << "Bus " << i + 1
                << " V=" << result.voltages[i]
                << " angle(rad)=" << result.angles[i]
                << " angle(deg)=" << angleDegrees
                << std::endl;
        }

        outFile << std::endl;
        outFile << "================ SNAGE PO CVOROVIMA ================" << std::endl;

        for (const auto& busPower : result.busPowers)
        {
            outFile << "Bus " << busPower.busId
                << " type=" << busTypeToString(busPower.busType)
                << " Pcalc=" << busPower.pCalc
                << " Qcalc=" << busPower.qCalc
                << " Pnet=" << busPower.pNet
                << " Qnet=" << busPower.qNet
                << " dP=" << busPower.deltaP
                << " dQ=" << busPower.deltaQ
                << std::endl;
        }

        outFile << std::endl;
        outFile << "================ TOKOVI SNAGA PO GRANAMA ================" << std::endl;

        for (const auto& branchFlow : result.branchFlows)
        {
            outFile << std::endl;
            outFile << "Branch " << branchFlow.from << " - " << branchFlow.to << std::endl;

            outFile << "S" << branchFlow.from << branchFlow.to
                << " = P" << branchFlow.from << branchFlow.to
                << " + jQ" << branchFlow.from << branchFlow.to
                << " = " << branchFlow.pFromTo
                << " + j" << branchFlow.qFromTo
                << std::endl;

            outFile << "S" << branchFlow.to << branchFlow.from
                << " = P" << branchFlow.to << branchFlow.from
                << " + jQ" << branchFlow.to << branchFlow.from
                << " = " << branchFlow.pToFrom
                << " + j" << branchFlow.qToFrom
                << std::endl;

            outFile << "Gubici na grani " << branchFlow.from << " - " << branchFlow.to
                << ": Ploss=" << branchFlow.pLoss
                << " Qloss=" << branchFlow.qLoss
                << std::endl;
        }

        outFile.close();

        std::cout << std::endl;
        std::cout << "Rezultati su upisani u fajl: " << fileName << std::endl;
    }
}

int main()
{
    std::cout << "SREES 2026 - Power Flow in Polar Coordinates" << std::endl;

    const auto buses = DataReader::readBuses("data/bus.txt");
    const auto branches = DataReader::readBranches("data/branch.txt");

    std::cout << std::endl;
    std::cout << "Ucitan broj cvorova: " << buses.size() << std::endl;

    for (const auto& bus : buses)
    {
        std::cout << "Bus " << bus.id
            << " type=" << busTypeToString(bus.type)
            << " V=" << bus.voltage
            << " angle=" << bus.angle
            << " Pg=" << bus.pg
            << " Qg=" << bus.qg
            << " Pl=" << bus.pl
            << " Ql=" << bus.ql
            << std::endl;
    }

    std::cout << std::endl;
    std::cout << "Ucitan broj grana: " << branches.size() << std::endl;

    for (const auto& branch : branches)
    {
        std::cout << "Branch " << branch.from
            << " - " << branch.to
            << " R=" << branch.r
            << " X=" << branch.x
            << " B=" << branch.b
            << std::endl;
    }

    const auto yBus = YBusBuilder::buildDenseYBus(buses, branches);

    std::cout << std::endl;
    std::cout << "Ybus matrica:" << std::endl;

    for (const auto& row : yBus)
    {
        for (const auto& value : row)
        {
            std::cout << "(" << value.real()
                << ", " << value.imag()
                << ") ";
        }

        std::cout << std::endl;
    }

    YBusBuilder::createNatIdSparseYBus(yBus);

    PowerFlowSolver solver;
    const auto result = solver.solve(buses, branches);

    std::cout << std::endl;
    std::cout << "Rezultat solvera:" << std::endl;
    std::cout << "Converged: " << result.converged << std::endl;
    std::cout << "Iterations: " << result.iterations << std::endl;
    std::cout << "Max mismatch: " << result.maxMismatch << std::endl;

    std::cout << std::endl;
    std::cout << "Rezultati spremljeni u PowerFlowResult:" << std::endl;
    std::cout << "Broj sacuvanih napona: " << result.voltages.size() << std::endl;
    std::cout << "Broj sacuvanih uglova: " << result.angles.size() << std::endl;
    std::cout << "Broj sacuvanih rezultata po cvorovima: "
        << result.busPowers.size() << std::endl;
    std::cout << "Broj sacuvanih tokova po granama: "
        << result.branchFlows.size() << std::endl;

    exportResultsToTextFile(
        "power_flow_results.txt",
        result);

    return 0;
}