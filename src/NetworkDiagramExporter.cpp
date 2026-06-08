#include "NetworkDiagramExporter.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

namespace
{
    struct SvgPoint
    {
        double x = 0.0;
        double y = 0.0;
    };

    int findBusIndexById(
        const std::vector<Bus>& buses,
        int busId)
    {
        for (int i = 0; i < static_cast<int>(buses.size()); ++i)
        {
            if (buses[i].id == busId)
            {
                return i;
            }
        }

        return -1;
    }

    std::vector<SvgPoint> calculateBusPositions(
        const std::vector<Bus>& buses)
    {
        std::vector<SvgPoint> positions;

        const int numberOfBuses = static_cast<int>(buses.size());
        positions.resize(numberOfBuses);

        if (numberOfBuses == 0)
        {
            return positions;
        }

        const double centerX = 500.0;
        const double centerY = 260.0;
        const double radius = 140.0;
        const double pi = 3.14159265358979323846;

        for (int i = 0; i < numberOfBuses; ++i)
        {
            const double angle =
                -pi / 2.0 +
                2.0 * pi * static_cast<double>(i) / static_cast<double>(numberOfBuses);

            positions[i].x = centerX + radius * std::cos(angle);
            positions[i].y = centerY + radius * std::sin(angle);
        }

        return positions;
    }

    std::string formatDouble(
        double value,
        int precision)
    {
        std::ostringstream stream;
        stream << std::fixed << std::setprecision(precision) << value;
        return stream.str();
    }
}

bool NetworkDiagramExporter::exportToSvg(
    const std::vector<Bus>& buses,
    const std::vector<Branch>& branches,
    const PowerFlowResult& result,
    const std::string& outputFilePath,
    std::string& statusMessage)
{
    std::ofstream file(outputFilePath);

    if (!file.is_open())
    {
        statusMessage = "Network diagram file: saving failed. Could not open SVG file.";
        return false;
    }

    const auto positions = calculateBusPositions(buses);

    file << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    file << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1000\" height=\"560\" viewBox=\"0 0 1000 560\">\n";

    file << "<rect x=\"0\" y=\"0\" width=\"1000\" height=\"560\" fill=\"white\"/>\n";
    file << "<rect x=\"20\" y=\"20\" width=\"960\" height=\"520\" fill=\"none\" stroke=\"black\" stroke-width=\"2\"/>\n";

    file << "<text x=\"500\" y=\"55\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"24\" font-weight=\"bold\">";
    file << "SREES 2026 - Power Flow Network Diagram";
    file << "</text>\n";

    file << "<text x=\"500\" y=\"85\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"15\">";
    file << "Project: SREES_2026_Osmanbasic_PFPolar";
    file << "</text>\n";

    file << "<text x=\"500\" y=\"110\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"14\">";
    file << "Topology generated automatically from bus.txt and branch.txt";
    file << "</text>\n";

    for (const auto& branch : branches)
    {
        const int fromIndex = findBusIndexById(buses, branch.from);
        const int toIndex = findBusIndexById(buses, branch.to);

        if (fromIndex < 0 || toIndex < 0)
        {
            continue;
        }

        const auto& p1 = positions[fromIndex];
        const auto& p2 = positions[toIndex];

        file << "<line x1=\"" << p1.x << "\" y1=\"" << p1.y
            << "\" x2=\"" << p2.x << "\" y2=\"" << p2.y
            << "\" stroke=\"black\" stroke-width=\"3\"/>\n";

        const double midX = (p1.x + p2.x) / 2.0;
        const double midY = (p1.y + p2.y) / 2.0;

        file << "<text x=\"" << midX + 8.0 << "\" y=\"" << midY - 8.0
            << "\" font-family=\"Arial\" font-size=\"13\" fill=\"black\">";
        file << branch.from << "-" << branch.to;
        file << "</text>\n";

        file << "<text x=\"" << midX + 8.0 << "\" y=\"" << midY + 10.0
            << "\" font-family=\"Arial\" font-size=\"11\" fill=\"black\">";
        file << "R=" << formatDouble(branch.r, 3)
            << ", X=" << formatDouble(branch.x, 3);
        file << "</text>\n";
    }

    for (int i = 0; i < static_cast<int>(buses.size()); ++i)
    {
        const auto& bus = buses[i];
        const auto& position = positions[i];

        const char* fillColor = "#BFDBFE";

        if (bus.type == BusType::Slack)
        {
            fillColor = "#FFE08A";
        }
        else if (bus.type == BusType::PV)
        {
            fillColor = "#A7F3D0";
        }

        file << "<circle cx=\"" << position.x << "\" cy=\"" << position.y
            << "\" r=\"32\" fill=\"" << fillColor
            << "\" stroke=\"black\" stroke-width=\"3\"/>\n";

        file << "<text x=\"" << position.x << "\" y=\"" << position.y + 6
            << "\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"20\" font-weight=\"bold\">";
        file << bus.id;
        file << "</text>\n";

        file << "<text x=\"" << position.x << "\" y=\"" << position.y + 52
            << "\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"14\" font-weight=\"bold\">";
        file << "Bus " << bus.id << " [" << busTypeToString(bus.type) << "]";
        file << "</text>\n";

        if (i < static_cast<int>(result.voltages.size()) &&
            i < static_cast<int>(result.angles.size()))
        {
            const double angleDegrees =
                result.angles[i] * 180.0 / 3.14159265358979323846;

            file << "<text x=\"" << position.x << "\" y=\"" << position.y + 72
                << "\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"13\">";
            file << "V=" << formatDouble(result.voltages[i], 4) << " pu";
            file << "</text>\n";

            file << "<text x=\"" << position.x << "\" y=\"" << position.y + 90
                << "\" text-anchor=\"middle\" font-family=\"Arial\" font-size=\"13\">";
            file << "angle=" << formatDouble(angleDegrees, 2) << " deg";
            file << "</text>\n";
        }
    }

    file << "<rect x=\"60\" y=\"440\" width=\"220\" height=\"78\" fill=\"white\" stroke=\"black\" stroke-width=\"1\"/>\n";
    file << "<text x=\"80\" y=\"462\" font-family=\"Arial\" font-size=\"14\" font-weight=\"bold\">Legend</text>\n";

    file << "<circle cx=\"83\" cy=\"482\" r=\"10\" fill=\"#FFE08A\" stroke=\"black\"/>\n";
    file << "<text x=\"105\" y=\"487\" font-family=\"Arial\" font-size=\"13\">SLACK bus</text>\n";

    file << "<circle cx=\"83\" cy=\"502\" r=\"10\" fill=\"#A7F3D0\" stroke=\"black\"/>\n";
    file << "<text x=\"105\" y=\"507\" font-family=\"Arial\" font-size=\"13\">PV bus</text>\n";

    file << "<circle cx=\"183\" cy=\"482\" r=\"10\" fill=\"#BFDBFE\" stroke=\"black\"/>\n";
    file << "<text x=\"205\" y=\"487\" font-family=\"Arial\" font-size=\"13\">PQ bus</text>\n";

    file << "</svg>\n";

    file.close();

    statusMessage = "Network diagram file: " + outputFilePath;
    return true;
}

const char* NetworkDiagramExporter::busTypeToString(
    BusType busType)
{
    if (busType == BusType::Slack)
    {
        return "SLACK";
    }

    if (busType == BusType::PV)
    {
        return "PV";
    }

    if (busType == BusType::PQ)
    {
        return "PQ";
    }

    return "UNKNOWN";
}