#include "DataReader.h"
#include "YBusBuilder.h"
#include "PowerFlowSolver.h"
#include <iostream>
#include <string>

std::string busTypeToString(BusType type)
{
    if (type == BusType::Slack)
    {
        return "SLACK";
    }

    if (type == BusType::PV)
    {
        return "PV";
    }

    return "PQ";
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
        std::cout << "Branch " << branch.from << " - " << branch.to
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
            std::cout << "(" << value.real() << ", " << value.imag() << ") ";
        }

        std::cout << std::endl;
    }
    YBusBuilder::buildNatIDSparseYBus(buses, branches);
    PowerFlowSolver solver;
    const auto result = solver.solve(buses, branches);

    std::cout << std::endl;
    std::cout << "Rezultat solvera:" << std::endl;
    std::cout << "Converged: " << result.converged << std::endl;
    std::cout << "Iterations: " << result.iterations << std::endl;
    std::cout << "Max mismatch: " << result.maxMismatch << std::endl;
    return 0;
}