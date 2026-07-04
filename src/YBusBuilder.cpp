#include "YBusBuilder.h"

#include <cmath>
#include <complex>
#include <iostream>

#include <sparse/ISolver.h>
#include <sparse/Format.h>

void YBusBuilder::buildYBus(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches,
    YBusData& yBusData)
{
    const int numberOfBuses =
        static_cast<int>(buses.size());

    if (yBusData.numberOfBuses != numberOfBuses)
    {
        yBusData.numberOfBuses = numberOfBuses;

        yBusData.gMatrix.setDimension(
            numberOfBuses,
            numberOfBuses);

        yBusData.bMatrix.setDimension(
            numberOfBuses,
            numberOfBuses);
    }

    initializeDenseMatrices(yBusData);

    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    for (const auto& branch : branches)
    {
        const int fromIndex = branch.from - 1;
        const int toIndex = branch.to - 1;

        if (fromIndex < 0 || fromIndex >= numberOfBuses ||
            toIndex < 0 || toIndex >= numberOfBuses)
        {
            std::cout
                << "Greska: grana "
                << branch.from
                << "-"
                << branch.to
                << " pokazuje na cvor koji ne postoji."
                << std::endl;

            continue;
        }

        const std::complex<double> impedance(
            branch.r,
            branch.x);

        if (std::abs(impedance) < 1e-12)
        {
            std::cout
                << "Greska: impedansa grane "
                << branch.from
                << "-"
                << branch.to
                << " je jednaka nuli."
                << std::endl;

            continue;
        }

        const std::complex<double> admittance =
            1.0 / impedance;

        const double gSeries =
            admittance.real();

        const double bSeries =
            admittance.imag();

        const double bShunt =
            branch.b / 2.0;

        /*
            Yii = yij + jB/2
            Yjj = yij + jB/2
            Yij = -yij
            Yji = -yij
        */

        gManipulator(fromIndex, fromIndex) += gSeries;
        bManipulator(fromIndex, fromIndex) +=
            bSeries + bShunt;

        gManipulator(toIndex, toIndex) += gSeries;
        bManipulator(toIndex, toIndex) +=
            bSeries + bShunt;

        gManipulator(fromIndex, toIndex) -= gSeries;
        bManipulator(fromIndex, toIndex) -= bSeries;

        gManipulator(toIndex, fromIndex) -= gSeries;
        bManipulator(toIndex, fromIndex) -= bSeries;
    }

    createNatIdSparseYBus(yBusData);

    std::cout << std::endl;
    std::cout
        << "natID dense G i B matrice Ybus su formirane."
        << std::endl;
}

void YBusBuilder::initializeDenseMatrices(
    YBusData& yBusData)
{
    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    for (int row = 0; row < yBusData.numberOfBuses; ++row)
    {
        for (int column = 0;
            column < yBusData.numberOfBuses;
            ++column)
        {
            gManipulator(row, column) = 0.0;
            bManipulator(row, column) = 0.0;
        }
    }
}

void YBusBuilder::createNatIdSparseYBus(
    YBusData& yBusData)
{
    const int numberOfBuses =
        yBusData.numberOfBuses;

    const int numberOfNonZeroElements =
        countNonZeroElements(yBusData);

    sparse::CmplxSolverReleaser sparseYBus(
        sparse::createCmplxSolver(
            numberOfBuses,
            numberOfNonZeroElements,
            sparse::Symmetry::NonSymmetric,
            sparse::SolverType::LU,
            sparse::Pivoting::DiagonalMultiPass));

    td::cmplx zeroValue(0.0, 0.0);

    sparseYBus->populateDiagonals(zeroValue);

    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    for (int row = 0; row < numberOfBuses; ++row)
    {
        for (int column = 0;
            column < numberOfBuses;
            ++column)
        {
            const double gij =
                gManipulator(row, column);

            const double bij =
                bManipulator(row, column);

            if (isNonZero(gij) || isNonZero(bij))
            {
                sparseYBus->addTriple(
                    row,
                    column,
                    td::cmplx(gij, bij));
            }
        }
    }

    std::cout << std::endl;
    std::cout
        << "natID sparse kompleksna Ybus matrica je formirana."
        << std::endl;

    std::cout
        << "Broj cvorova u sparse Ybus: "
        << numberOfBuses
        << std::endl;

    std::cout
        << "Broj nenultih elemenata u sparse Ybus: "
        << numberOfNonZeroElements
        << std::endl;
}

int YBusBuilder::countNonZeroElements(
    YBusData& yBusData)
{
    int numberOfNonZeroElements = 0;

    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    for (int row = 0; row < yBusData.numberOfBuses; ++row)
    {
        for (int column = 0;
            column < yBusData.numberOfBuses;
            ++column)
        {
            const double gij =
                gManipulator(row, column);

            const double bij =
                bManipulator(row, column);

            if (isNonZero(gij) || isNonZero(bij))
            {
                numberOfNonZeroElements++;
            }
        }
    }

    return numberOfNonZeroElements;
}

bool YBusBuilder::isNonZero(
    double value)
{
    return std::abs(value) > 1e-12;
}