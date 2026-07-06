#include "YBusBuilder.h"

#include <cmath>
#include <complex>
#include <iostream>

#include <sparse/Format.h>

namespace
{
    constexpr double pi =
        3.14159265358979323846;

    double degreesToRadians(
        double degrees)
    {
        return degrees * pi / 180.0;
    }

    void addComplexValue(
        dense::DblMatrix& gMatrix,
        dense::DblMatrix& bMatrix,
        int row,
        int column,
        const std::complex<double>& value)
    {
        auto gManipulator =
            gMatrix.getManipulator();

        auto bManipulator =
            bMatrix.getManipulator();

        gManipulator(row, column) +=
            value.real();

        bManipulator(row, column) +=
            value.imag();
    }
}

void YBusBuilder::buildYBus(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches,
    YBusData& yBusData)
{
    const int numberOfBuses =
        static_cast<int>(buses.size());

    if (yBusData.numberOfBuses != numberOfBuses)
    {
        yBusData.numberOfBuses =
            numberOfBuses;

        yBusData.gMatrix.setDimension(
            numberOfBuses,
            numberOfBuses);

        yBusData.bMatrix.setDimension(
            numberOfBuses,
            numberOfBuses);
    }

    initializeDenseMatrices(yBusData);

    for (const auto& branch : branches)
    {
        const int fromIndex =
            branch.from - 1;

        const int toIndex =
            branch.to - 1;

        if (fromIndex < 0
            || fromIndex >= numberOfBuses
            || toIndex < 0
            || toIndex >= numberOfBuses)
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

        const std::complex<double> seriesAdmittance =
            1.0 / impedance;

        const std::complex<double> shuntAdmittance(
            0.0,
            branch.b / 2.0);

        /*
            Kompleksni tap transformatora je na "from" strani:

            t = a * exp(j * phi)

            Yff = (y + jB/2) / |t|^2
            Yft = -y / conj(t)
            Ytf = -y / t
            Ytt = y + jB/2

            Za obican vod:
            a = 1, phi = 0, t = 1
        */
        const double phaseShiftRadians =
            degreesToRadians(
                branch.phaseShiftDegrees);

        const std::complex<double> complexTap =
            std::polar(
                branch.tapMagnitude,
                phaseShiftRadians);

        const double tapMagnitudeSquared =
            std::norm(complexTap);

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

        addComplexValue(
            yBusData.gMatrix,
            yBusData.bMatrix,
            fromIndex,
            fromIndex,
            yFromFrom);

        addComplexValue(
            yBusData.gMatrix,
            yBusData.bMatrix,
            fromIndex,
            toIndex,
            yFromTo);

        addComplexValue(
            yBusData.gMatrix,
            yBusData.bMatrix,
            toIndex,
            fromIndex,
            yToFrom);

        addComplexValue(
            yBusData.gMatrix,
            yBusData.bMatrix,
            toIndex,
            toIndex,
            yToTo);
    }

    /*
        Shunt admitanse direktno na cvorovima:

        Yii = Yii + Gsh + jBsh
    */
    for (int i = 0;
        i < numberOfBuses;
        ++i)
    {
        const std::complex<double> busShunt(
            buses[i].gSh,
            buses[i].bSh);

        addComplexValue(
            yBusData.gMatrix,
            yBusData.bMatrix,
            i,
            i,
            busShunt);
    }

    /*
        Nakon formiranja dense G i B prikaza, pravi se i trajno cuva
        natID sparse kompleksni prikaz Ybus matrice.
    */
    createNatIdSparseYBus(yBusData);

    std::cout << std::endl;
    std::cout
        << "natID dense G i B matrice Ybus su formirane."
        << std::endl;

    std::cout
        << "natID sparse kompleksna Ybus matrica je aktivno sacuvana."
        << std::endl;
}

void YBusBuilder::initializeDenseMatrices(
    YBusData& yBusData)
{
    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    for (int row = 0;
        row < yBusData.numberOfBuses;
        ++row)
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

    /*
        Stara sparse Ybus, ako postoji, automatski se oslobadja
        dodjelom novog natID releaser objekta.
    */
    yBusData.sparseYBus =
        sparse::createCmplxSolver(
            numberOfBuses,
            numberOfNonZeroElements,
            sparse::Symmetry::NonSymmetric,
            sparse::SolverType::LU,
            sparse::Pivoting::DiagonalMultiPass);

    td::cmplx zeroValue(
        0.0,
        0.0);

    yBusData.sparseYBus->populateDiagonals(
        zeroValue);

    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    for (int row = 0;
        row < numberOfBuses;
        ++row)
    {
        for (int column = 0;
            column < numberOfBuses;
            ++column)
        {
            const double gij =
                gManipulator(row, column);

            const double bij =
                bManipulator(row, column);

            if (isNonZero(gij)
                || isNonZero(bij))
            {
                yBusData.sparseYBus->addTriple(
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
    const YBusData& yBusData)
{
    int numberOfNonZeroElements = 0;

    auto gManipulator =
        yBusData.gMatrix.getManipulator();

    auto bManipulator =
        yBusData.bMatrix.getManipulator();

    for (int row = 0;
        row < yBusData.numberOfBuses;
        ++row)
    {
        for (int column = 0;
            column < yBusData.numberOfBuses;
            ++column)
        {
            const double gij =
                gManipulator(row, column);

            const double bij =
                bManipulator(row, column);

            if (isNonZero(gij)
                || isNonZero(bij))
            {
                ++numberOfNonZeroElements;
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