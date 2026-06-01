#pragma once

#include "Bus.h"
#include "Branch.h"

#include <complex>
#include <vector>

class YBusBuilder
{
public:
    using Complex = std::complex<double>;
    using ComplexMatrix = std::vector<std::vector<Complex>>;

    static ComplexMatrix buildDenseYBus(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches);

    static void testBuildNatIDSparseYBus(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches);
};