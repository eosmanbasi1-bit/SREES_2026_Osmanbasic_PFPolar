#pragma once

#include "Bus.h"
#include "Branch.h"

#include <dense/Matrix.h>

#include <vector>

class YBusBuilder
{
public:
    struct YBusData
    {
        int numberOfBuses = 0;

        dense::DblMatrix gMatrix;
        dense::DblMatrix bMatrix;

        explicit YBusData(int numberOfBusesValue = 0)
            : numberOfBuses(numberOfBusesValue)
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

    static void createNatIdSparseYBus(
        YBusData& yBusData);

private:
    static void initializeDenseMatrices(
        YBusData& yBusData);

    static int countNonZeroElements(
        YBusData& yBusData);

    static bool isNonZero(
        double value);
};