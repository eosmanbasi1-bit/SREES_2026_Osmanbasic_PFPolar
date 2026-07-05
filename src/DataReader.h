#pragma once

#include "Bus.h"
#include "Branch.h"

#include <string>
#include <vector>

class DataReader
{
public:
    static std::vector<Bus> readBuses(
        const std::string& filePath);

    static std::vector<Branch> readBranches(
        const std::string& filePath);

    static bool validateInputData(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        std::string& errorMessage);

private:
    static BusType parseBusType(
        const std::string& type);

    static std::string toUpperCase(
        const std::string& text);

    static bool isEmptyOrCommentLine(
        const std::string& line);

    static bool busExists(
        const std::vector<Bus>& buses,
        int busId);

    static int countSlackBuses(
        const std::vector<Bus>& buses);

    static bool isFinite(
        double value);
};
