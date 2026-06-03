#include "YBusBuilder.h"

#include <cmath>
#include <complex>
#include <iostream>

#include <sparse/ISolver.h>
#include <sparse/Format.h>

YBusBuilder::ComplexMatrix YBusBuilder::buildDenseYBus(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches)
{
    const int numberOfBuses = static_cast<int>(buses.size());

    ComplexMatrix yBus(
        numberOfBuses,
        std::vector<Complex>(numberOfBuses, Complex(0.0, 0.0)));

    for (const auto& branch : branches)
    {
        const int fromIndex = branch.from - 1;
        const int toIndex = branch.to - 1;

        const Complex impedance(branch.r, branch.x);
        const Complex admittance = 1.0 / impedance;
        const Complex shuntAdmittance(0.0, branch.b / 2.0);

        yBus[fromIndex][fromIndex] += admittance + shuntAdmittance;
        yBus[toIndex][toIndex] += admittance + shuntAdmittance;

        yBus[fromIndex][toIndex] -= admittance;
        yBus[toIndex][fromIndex] -= admittance;
    }

    return yBus;
}

void YBusBuilder::createNatIdSparseYBus(
    const ComplexMatrix& yBus)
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
            const Complex value = yBus[row][column];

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

int YBusBuilder::countNonZeroElements(
    const ComplexMatrix& matrix)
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