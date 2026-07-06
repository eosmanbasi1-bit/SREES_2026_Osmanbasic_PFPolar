#pragma once

#include "Bus.h"
#include "Branch.h"

#include <dense/Matrix.h>
#include <sparse/ISolver.h>

#include <vector>

class YBusBuilder
{
public:
    struct YBusData
    {
        int numberOfBuses = 0;

        /*
            Sparse kompleksni zapis Ybus matrice.

            Ybus je po prirodi rijetka matrica, pa se trajno cuva
            preko natID sparse strukture.

            Dense G i B matrice ostaju zbog postojeceg stabilnog
            Newton-Raphson proracuna.
        */
        sparse::CmplxSolverReleaser sparseYBus;

        dense::DblMatrix gMatrix;
        dense::DblMatrix bMatrix;

        explicit YBusData(int numberOfBusesValue = 0)
            : numberOfBuses(numberOfBusesValue)
            , sparseYBus(nullptr)
            , gMatrix(numberOfBusesValue, numberOfBusesValue)
            , bMatrix(numberOfBusesValue, numberOfBusesValue)
        {
        }
    };

public:
    static void buildYBus(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        YBusData& yBusData);

private:
    static void initializeDenseMatrices(
        YBusData& yBusData);

    static void createNatIdSparseYBus(
        YBusData& yBusData);

    static int countNonZeroElements(
        const YBusData& yBusData);

    static bool isNonZero(
        double value);
};