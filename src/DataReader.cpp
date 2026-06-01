#include "DataReader.h"

#include <fstream>
#include <iostream>
#include <sstream>

BusType DataReader::parseBusType(const std::string& type)
{
    if (type == "SLACK")
    {
        return BusType::Slack;
    }

    if (type == "PV")
    {
        return BusType::PV;
    }

    return BusType::PQ;
}

std::vector<Bus> DataReader::readBuses(const std::string& filePath)
{
    std::vector<Bus> buses;

    std::ifstream file(filePath);

    if (!file.is_open())
    {
        std::cout << "Greska: ne mogu otvoriti fajl " << filePath << std::endl;
        return buses;
    }

    std::string line;

    while (std::getline(file, line))
    {
        if (line.empty() || line[0] == '#')
        {
            continue;
        }

        std::stringstream ss(line);

        Bus bus;
        std::string type;

        ss >> bus.id >> type >> bus.voltage >> bus.angle
            >> bus.pg >> bus.qg >> bus.pl >> bus.ql;

        bus.type = parseBusType(type);

        buses.push_back(bus);
    }

    return buses;
}

std::vector<Branch> DataReader::readBranches(const std::string& filePath)
{
    std::vector<Branch> branches;

    std::ifstream file(filePath);

    if (!file.is_open())
    {
        std::cout << "Greska: ne mogu otvoriti fajl " << filePath << std::endl;
        return branches;
    }

    std::string line;

    while (std::getline(file, line))
    {
        if (line.empty() || line[0] == '#')
        {
            continue;
        }

        std::stringstream ss(line);

        Branch branch;

        ss >> branch.from >> branch.to >> branch.r >> branch.x >> branch.b;

        branches.push_back(branch);
    }

    return branches;
}