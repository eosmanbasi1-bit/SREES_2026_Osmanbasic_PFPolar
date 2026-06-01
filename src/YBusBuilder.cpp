#include "YBusBuilder.h"
#include <sparse/ISolver.h>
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