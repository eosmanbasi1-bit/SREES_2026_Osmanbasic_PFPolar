#include "Bus.h"
#include "Branch.h"
#include "DataReader.h"
#include "YBusBuilder.h"
#include "PowerFlowSolver.h"

#include <complex>
#include <iostream>
#include <string>
#include <vector>

#include <sparse/ISolver.h>
#include <sparse/Format.h>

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

    int countNonZeroElements(const YBusBuilder::ComplexMatrix& matrix)
    {
        int numberOfNonZeroElements = 0;

        for (int row = 0; row < static_cast<int>(matrix.size()); ++row)
        {
            for (int column = 0; column < static_cast<int>(matrix[row].size()); ++column)
            {
                if (std::abs(matrix[row][column]) > 1e-12)
                {
                    numberOfNonZeroElements++;
                }
            }
        }

        return numberOfNonZeroElements;
    }

    void createNatIdSparseYBus(const YBusBuilder::ComplexMatrix& yBus)
    {
        const int numberOfBuses = static_cast<int>(yBus.size());
        const int numberOfNonZeroElements = countNonZeroElements(yBus);

        sparse::CmplxSolverReleaser sparseYBus(
            sparse::createCmplxSolver(
                numberOfBuses,
                numberOfNonZeroElements,
                sparse::Symmetry::NonSymmetric,
                sparse::SolverType::LU,
                sparse::Pivoting::DiagonalMultiPass));

        td::cmplx zeroValue(0.0, 0.0);
        sparseYBus->populateDiagonals(zeroValue);

        for (int row = 0; row < numberOfBuses; ++row)
        {
            for (int column = 0; column < numberOfBuses; ++column)
            {
                const std::complex<double> value = yBus[row][column];

                if (std::abs(value) > 1e-12)
                {
                    sparseYBus->addTriple(row, column, value);
                }
            }
        }

        std::cout << std::endl;
        std::cout << "natID sparse Ybus je stvarno popunjen." << std::endl;
        std::cout << "Broj cvorova u sparse Ybus: " << numberOfBuses << std::endl;
        std::cout << "Broj nenultih elemenata u sparse Ybus: "
            << numberOfNonZeroElements << std::endl;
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

    createNatIdSparseYBus(yBus);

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

    return 0;
}