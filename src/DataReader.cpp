#include "DataReader.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

BusType DataReader::parseBusType(
    const std::string& type)
{
    const std::string upperType =
        toUpperCase(type);

    if (upperType == "SLACK")
    {
        return BusType::Slack;
    }

    if (upperType == "PV")
    {
        return BusType::PV;
    }

    return BusType::PQ;
}

std::string DataReader::toUpperCase(
    const std::string& text)
{
    std::string upperText = text;

    std::transform(
        upperText.begin(),
        upperText.end(),
        upperText.begin(),
        [](unsigned char character)
        {
            return static_cast<char>(
                std::toupper(character));
        });

    return upperText;
}

bool DataReader::isEmptyOrCommentLine(
    const std::string& line)
{
    for (char character : line)
    {
        if (std::isspace(
            static_cast<unsigned char>(character)))
        {
            continue;
        }

        return character == '#';
    }

    return true;
}

std::vector<Bus> DataReader::readBuses(
    const std::string& filePath)
{
    std::vector<Bus> buses;

    std::ifstream file(filePath);

    if (!file.is_open())
    {
        std::cout
            << "Greska: ne mogu otvoriti fajl "
            << filePath
            << std::endl;

        return buses;
    }

    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line))
    {
        lineNumber++;

        if (isEmptyOrCommentLine(line))
        {
            continue;
        }

        std::stringstream ss(line);

        Bus bus;
        std::string type;

        if (!(ss
            >> bus.id
            >> type
            >> bus.voltage
            >> bus.angle
            >> bus.pg
            >> bus.qg
            >> bus.pl
            >> bus.ql))
        {
            std::cout
                << "Greska u fajlu "
                << filePath
                << ", red "
                << lineNumber
                << ": neispravan format reda za cvor."
                << std::endl;

            continue;
        }

        const std::string upperType =
            toUpperCase(type);

        if (upperType != "SLACK"
            && upperType != "PV"
            && upperType != "PQ")
        {
            std::cout
                << "Greska u fajlu "
                << filePath
                << ", red "
                << lineNumber
                << ": nepoznat tip cvora '"
                << type
                << "'."
                << std::endl;

            continue;
        }

        bus.type =
            parseBusType(upperType);

        // Opcionalno: Gsh Bsh.
        if (ss >> bus.gSh)
        {
            if (!(ss >> bus.bSh))
            {
                std::cout
                    << "Greska u fajlu "
                    << filePath
                    << ", red "
                    << lineNumber
                    << ": nakon Gsh mora biti unesen i Bsh."
                    << std::endl;

                continue;
            }

            // Opcionalno iza Gsh i Bsh: Qmin Qmax.
            if (ss >> bus.qMin)
            {
                if (!(ss >> bus.qMax))
                {
                    std::cout
                        << "Greska u fajlu "
                        << filePath
                        << ", red "
                        << lineNumber
                        << ": nakon Qmin mora biti unesen i Qmax."
                        << std::endl;

                    continue;
                }

                bus.hasReactivePowerLimits = true;
            }
            else
            {
                bus.qMin = 0.0;
                bus.qMax = 0.0;
                bus.hasReactivePowerLimits = false;
            }
        }
        else
        {
            bus.gSh = 0.0;
            bus.bSh = 0.0;
            bus.qMin = 0.0;
            bus.qMax = 0.0;
            bus.hasReactivePowerLimits = false;
        }

        buses.push_back(bus);
    }

    return buses;
}

std::vector<Branch> DataReader::readBranches(
    const std::string& filePath)
{
    std::vector<Branch> branches;

    std::ifstream file(filePath);

    if (!file.is_open())
    {
        std::cout
            << "Greska: ne mogu otvoriti fajl "
            << filePath
            << std::endl;

        return branches;
    }

    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line))
    {
        lineNumber++;

        if (isEmptyOrCommentLine(line))
        {
            continue;
        }

        std::stringstream ss(line);

        Branch branch;

        if (!(ss
            >> branch.from
            >> branch.to
            >> branch.r
            >> branch.x
            >> branch.b))
        {
            std::cout
                << "Greska u fajlu "
                << filePath
                << ", red "
                << lineNumber
                << ": neispravan format reda za granu."
                << std::endl;

            continue;
        }

        // Opcionalno: tapMagnitude phaseShiftDegrees.
        if (ss >> branch.tapMagnitude)
        {
            if (!(ss >> branch.phaseShiftDegrees))
            {
                std::cout
                    << "Greska u fajlu "
                    << filePath
                    << ", red "
                    << lineNumber
                    << ": nakon tap omjera mora biti unesen i fazni pomak."
                    << std::endl;

                continue;
            }
        }
        else
        {
            branch.tapMagnitude = 1.0;
            branch.phaseShiftDegrees = 0.0;
        }

        branches.push_back(branch);
    }

    return branches;
}

bool DataReader::validateInputData(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches,
    std::string& errorMessage)
{
    errorMessage.clear();

    if (buses.empty())
    {
        errorMessage =
            "Nije ucitan nijedan cvor. Provjeri fajl sa cvorovima.";

        return false;
    }

    if (branches.empty())
    {
        errorMessage =
            "Nije ucitana nijedna grana. Provjeri fajl sa granama.";

        return false;
    }

    const int slackBusCount =
        countSlackBuses(buses);

    if (slackBusCount == 0)
    {
        errorMessage =
            "Mreza mora imati tacno jedan SLACK cvor, a trenutno nema nijedan.";

        return false;
    }

    if (slackBusCount > 1)
    {
        errorMessage =
            "Mreza mora imati tacno jedan SLACK cvor, a trenutno ih ima vise.";

        return false;
    }

    bool hasUnknownStateVariable = false;

    for (int i = 0;
        i < static_cast<int>(buses.size());
        ++i)
    {
        const Bus& bus =
            buses[i];

        if (bus.id <= 0)
        {
            errorMessage =
                "ID cvora mora biti pozitivan broj.";

            return false;
        }

        if (bus.id != i + 1)
        {
            errorMessage =
                "Cvorovi moraju biti uneseni redom sa ID vrijednostima 1, 2, 3, ... "
                "Trenutni kod koristi ID cvora kao indeks matrice.";

            return false;
        }

        if (bus.voltage <= 0.0)
        {
            errorMessage =
                "Pocetna vrijednost napona svakog cvora mora biti veca od nule.";

            return false;
        }

        if (!isFinite(bus.voltage)
            || !isFinite(bus.angle)
            || !isFinite(bus.pg)
            || !isFinite(bus.qg)
            || !isFinite(bus.pl)
            || !isFinite(bus.ql)
            || !isFinite(bus.gSh)
            || !isFinite(bus.bSh)
            || !isFinite(bus.qMin)
            || !isFinite(bus.qMax))
        {
            errorMessage =
                "Podaci o cvoru sadrze neispravnu numericku vrijednost.";

            return false;
        }

        if (bus.hasReactivePowerLimits
            && bus.qMin > bus.qMax)
        {
            errorMessage =
                "Za cvor sa Q granicama mora vrijediti Qmin <= Qmax.";

            return false;
        }

        for (int j = i + 1;
            j < static_cast<int>(buses.size());
            ++j)
        {
            if (bus.id == buses[j].id)
            {
                errorMessage =
                    "Pronadjen je dupli ID cvora u fajlu sa cvorovima.";

                return false;
            }
        }

        if (bus.type == BusType::PV
            || bus.type == BusType::PQ)
        {
            hasUnknownStateVariable = true;
        }
    }

    if (!hasUnknownStateVariable)
    {
        errorMessage =
            "Mreza mora imati barem jedan PV ili PQ cvor da bi Newton-Raphson proracun imao nepoznate promjenljive.";

        return false;
    }

    for (const auto& branch : branches)
    {
        if (branch.from == branch.to)
        {
            errorMessage =
                "Grana ne smije povezivati cvor sam sa sobom.";

            return false;
        }

        if (!busExists(buses, branch.from))
        {
            errorMessage =
                "Grana pokazuje na from cvor koji ne postoji u fajlu sa cvorovima.";

            return false;
        }

        if (!busExists(buses, branch.to))
        {
            errorMessage =
                "Grana pokazuje na to cvor koji ne postoji u fajlu sa cvorovima.";

            return false;
        }

        if (std::abs(branch.r) < 1e-12
            && std::abs(branch.x) < 1e-12)
        {
            errorMessage =
                "Grana ima R = 0 i X = 0, pa se ne moze izracunati admitansa 1 / (R + jX).";

            return false;
        }

        if (branch.tapMagnitude <= 0.0)
        {
            errorMessage =
                "Tap omjer transformatora mora biti veci od nule.";

            return false;
        }

        if (!isFinite(branch.r)
            || !isFinite(branch.x)
            || !isFinite(branch.b)
            || !isFinite(branch.tapMagnitude)
            || !isFinite(branch.phaseShiftDegrees))
        {
            errorMessage =
                "Podaci o grani sadrze neispravnu numericku vrijednost.";

            return false;
        }
    }

    return true;
}

bool DataReader::busExists(
    const std::vector<Bus>& buses,
    int busId)
{
    for (const auto& bus : buses)
    {
        if (bus.id == busId)
        {
            return true;
        }
    }

    return false;
}

int DataReader::countSlackBuses(
    const std::vector<Bus>& buses)
{
    int count = 0;

    for (const auto& bus : buses)
    {
        if (bus.type == BusType::Slack)
        {
            count++;
        }
    }

    return count;
}

bool DataReader::isFinite(
    double value)
{
    return std::isfinite(value);
}
