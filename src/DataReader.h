#pragma once

#include "Bus.h"
#include "Branch.h"

#include <string>
#include <vector>

class DataReader
{
public:
    static std::vector<Bus> readBuses(const std::string& filePath);
    static std::vector<Branch> readBranches(const std::string& filePath);

private:
    static BusType parseBusType(const std::string& type);
};