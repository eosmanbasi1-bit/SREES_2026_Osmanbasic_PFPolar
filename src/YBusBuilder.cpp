#include "YBusBuilder.h"
#include <sparse/ISolver.h>
#include <iostream>
YBusBuilder::ComplexMatrix YBusBuilder::buildDenseYBus(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches)
{
    const int n = static_cast<int>(buses.size());

    ComplexMatrix yBus(
        n,
        std::vector<Complex>(n, Complex(0.0, 0.0)));

    for (const auto& branch : branches)
    {
        const int fromIndex = branch.from - 1;
        const int toIndex = branch.to - 1;

        const Complex z(branch.r, branch.x);
        const Complex y = Complex(1.0, 0.0) / z;
        const Complex yShunt(0.0, branch.b / 2.0);

        yBus[fromIndex][fromIndex] += y + yShunt;
        yBus[toIndex][toIndex] += y + yShunt;

        yBus[fromIndex][toIndex] -= y;
        yBus[toIndex][fromIndex] -= y;
    }

    return yBus;
}
void YBusBuilder::testBuildNatIDSparseYBus(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches)
{
    const int n = static_cast<int>(buses.size());

    // Procjena broja nenultih elemenata:
    // za svaku granu imamo 4 upisa: Yii, Yjj, Yij, Yji
    const int estimatedNonZeros = static_cast<int>(branches.size()) * 4 + n;

    sparse::CmplxSolverReleaser pSolver(
        sparse::createCmplxSolver(
            n,
            estimatedNonZeros,
            sparse::Symmetry::NonSymmetric,
            sparse::SolverType::LU));

    td::cmplx zeroValue(0.0, 0.0);
    pSolver->populateDiagonals(zeroValue);

    for (const auto& branch : branches)
    {
        const int fromIndex = branch.from - 1;
        const int toIndex = branch.to - 1;

        const Complex z(branch.r, branch.x);
        const Complex y = Complex(1.0, 0.0) / z;
        const Complex yShunt(0.0, branch.b / 2.0);

        const Complex diagonalValue = y + yShunt;
        const Complex offDiagonalValue = -y;

        pSolver->addTriple(
            fromIndex,
            fromIndex,
            td::cmplx(diagonalValue.real(), diagonalValue.imag()));

        pSolver->addTriple(
            toIndex,
            toIndex,
            td::cmplx(diagonalValue.real(), diagonalValue.imag()));

        pSolver->addTriple(
            fromIndex,
            toIndex,
            td::cmplx(offDiagonalValue.real(), offDiagonalValue.imag()));

        pSolver->addTriple(
            toIndex,
            fromIndex,
            td::cmplx(offDiagonalValue.real(), offDiagonalValue.imag()));
    }

    std::cout << std::endl;
    std::cout << "natID sparse Ybus je formiran." << std::endl;
}