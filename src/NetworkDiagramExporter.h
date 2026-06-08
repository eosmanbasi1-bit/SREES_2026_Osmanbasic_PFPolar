#pragma once

#include "Bus.h"
#include "Branch.h"
#include "PowerFlowSolver.h"

#include <string>
#include <vector>

class NetworkDiagramExporter
{
public:
    static bool exportToSvg(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowResult& result,
        const std::string& outputFilePath,
        std::string& statusMessage);

private:
    static const char* busTypeToString(BusType busType);
};