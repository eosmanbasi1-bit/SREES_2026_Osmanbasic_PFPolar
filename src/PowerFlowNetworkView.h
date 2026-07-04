#pragma once

#include "Bus.h"
#include "Branch.h"
#include "PowerFlowSolver.h"

#include <gui/Canvas.h>
#include <gui/Shape.h>
#include <gui/DrawableString.h>
#include <gui/Font.h>

#include <td/String.h>
#include <td/ColorID.h>

#include <cmath>
#include <vector>

class PowerFlowNetworkView : public gui::Canvas
{
protected:
    std::vector<Bus> _buses;
    std::vector<Branch> _branches;
    PowerFlowResult _result;
    bool _hasData = false;

public:
    PowerFlowNetworkView()
        : gui::Canvas({
            gui::InputDevice::Event::PrimaryClicks,
            gui::InputDevice::Event::SecondaryClicks,
            gui::InputDevice::Event::Zoom
            })
    {
    }

    bool getModelSize(gui::Size& modelSize) const override
    {
        modelSize.width = 1350.0;
        modelSize.height = 780.0;
        return true;
    }

    void setNetworkData(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowResult& result)
    {
        _buses = buses;
        _branches = branches;
        _result = result;
        _hasData = true;
    }

protected:
    const char* busTypeToString(BusType busType) const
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

    td::ColorID busFillColor(BusType busType) const
    {
        if (busType == BusType::Slack)
        {
            return td::ColorID::Yellow;
        }

        if (busType == BusType::PV)
        {
            return td::ColorID::Green;
        }

        if (busType == BusType::PQ)
        {
            return td::ColorID::LightBlue;
        }

        return td::ColorID::SysCtrlBack;
    }

    int findBusIndexById(int busId) const
    {
        for (int i = 0; i < static_cast<int>(_buses.size()); ++i)
        {
            if (_buses[i].id == busId)
            {
                return i;
            }
        }

        return -1;
    }

    void calculateBusPositions(
        std::vector<gui::Point>& positions) const
    {
        const int numberOfBuses =
            static_cast<int>(_buses.size());

        positions.clear();
        positions.resize(numberOfBuses);

        if (numberOfBuses == 0)
        {
            return;
        }

        /*
            Fiksni raspored za trosabirnicku mrezu:

                    1
                   / \
                  3---2
        */
        if (numberOfBuses == 3)
        {
            positions[0] = gui::Point(760.0, 190.0);
            positions[1] = gui::Point(985.0, 500.0);
            positions[2] = gui::Point(535.0, 500.0);
            return;
        }

        const double centerX = 800.0;
        const double centerY = 390.0;
        const double radius = 220.0;
        const double pi = 3.14159265358979323846;

        for (int i = 0; i < numberOfBuses; ++i)
        {
            const double angle =
                -pi / 2.0
                + 2.0 * pi
                * static_cast<double>(i)
                / static_cast<double>(numberOfBuses);

            positions[i] = gui::Point(
                centerX + radius * std::cos(angle),
                centerY + radius * std::sin(angle));
        }
    }

    void drawBackground() const
    {
        gui::Rect backgroundRect(
            0.0,
            0.0,
            1350.0,
            780.0);

        gui::Shape::drawRect(
            backgroundRect,
            td::ColorID::SysCtrlBack);

        gui::Rect outerBorder(
            15.0,
            15.0,
            1335.0,
            765.0);

        gui::Shape::drawRect(
            outerBorder,
            td::ColorID::SysText,
            2.0f);

        gui::Rect drawingArea(
            330.0,
            120.0,
            1290.0,
            690.0);

        gui::Shape::drawRect(
            drawingArea,
            td::ColorID::SysText,
            1.0f,
            td::LinePattern::Dot);
    }

    void drawTitle() const
    {
        td::String title(
            "Mreza nakon proracuna");

        gui::Rect titleRect(
            20.0,
            30.0,
            1330.0,
            60.0);

        gui::DrawableString::draw(
            title,
            titleRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);

        td::String subtitle(
            "Topologija mreze, tipovi cvorova i konacne vrijednosti napona");

        gui::Rect subtitleRect(
            20.0,
            62.0,
            1330.0,
            90.0);

        gui::DrawableString::draw(
            subtitle,
            subtitleRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawLegendItem(
        const gui::Point& position,
        td::ColorID fillColor,
        const char* title,
        const char* description) const
    {
        gui::Shape circleShape;

        circleShape.createCircle(
            gui::Circle(
                position.x,
                position.y,
                12.0),
            1.0f);

        circleShape.drawFillAndWire(
            fillColor,
            td::ColorID::SysText,
            1.0f);

        gui::DrawableString::draw(
            td::String(title),
            gui::Point(
                position.x + 28.0,
                position.y - 14.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        gui::DrawableString::draw(
            td::String(description),
            gui::Point(
                position.x + 28.0,
                position.y + 7.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    void drawLegend() const
    {
        gui::Rect legendRect(
            35.0,
            125.0,
            310.0,
            330.0);

        gui::Shape::drawRect(
            legendRect,
            td::ColorID::SysText,
            1.0f);

        gui::DrawableString::draw(
            td::String("Legenda"),
            gui::Point(58.0, 150.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        drawLegendItem(
            gui::Point(70.0, 190.0),
            td::ColorID::Yellow,
            "SLACK cvor",
            "V i ugao zadati");

        drawLegendItem(
            gui::Point(70.0, 245.0),
            td::ColorID::Green,
            "PV cvor",
            "P i modul V zadati");

        drawLegendItem(
            gui::Point(70.0, 300.0),
            td::ColorID::LightBlue,
            "PQ cvor",
            "P i Q zadati");
    }

    void drawCalculationInfo() const
    {
        gui::Rect infoRect(
            35.0,
            375.0,
            310.0,
            635.0);

        gui::Shape::drawRect(
            infoRect,
            td::ColorID::SysText,
            1.0f);

        gui::DrawableString::draw(
            td::String("Rezime proracuna"),
            gui::Point(58.0, 400.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String convergenceText;

        convergenceText.format(
            "Konvergencija: %s",
            _result.converged ? "DA" : "NE");

        gui::DrawableString::draw(
            convergenceText,
            gui::Point(58.0, 438.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String iterationText;

        iterationText.format(
            "Iteracije: %d",
            _result.iterations);

        gui::DrawableString::draw(
            iterationText,
            gui::Point(58.0, 466.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String mismatchText;

        mismatchText.format(
            "Max odstupanje: %.3e",
            _result.maxMismatch);

        gui::DrawableString::draw(
            mismatchText,
            gui::Point(58.0, 494.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        gui::DrawableString::draw(
            td::String("Upravljanje prikazom:"),
            gui::Point(58.0, 540.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        gui::DrawableString::draw(
            td::String("Lijevi klik ili tockic: uvecanje"),
            gui::Point(58.0, 568.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        gui::DrawableString::draw(
            td::String("Desni klik: umanjenje"),
            gui::Point(58.0, 596.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    gui::Point calculateGenericBranchLabelPosition(
        const gui::Point& p1,
        const gui::Point& p2,
        int branchIndex) const
    {
        const double middleX =
            (p1.x + p2.x) / 2.0;

        const double middleY =
            (p1.y + p2.y) / 2.0;

        const double dx =
            p2.x - p1.x;

        const double dy =
            p2.y - p1.y;

        const double length =
            std::sqrt(dx * dx + dy * dy);

        if (length < 1e-9)
        {
            return gui::Point(
                middleX,
                middleY);
        }

        const double normalX =
            -dy / length;

        const double normalY =
            dx / length;

        const double offset =
            branchIndex % 2 == 0
            ? 45.0
            : -45.0;

        return gui::Point(
            middleX + normalX * offset,
            middleY + normalY * offset);
    }

    gui::Point calculateBranchLabelPosition(
        const Branch& branch,
        const gui::Point& p1,
        const gui::Point& p2,
        int branchIndex) const
    {
        if (_buses.size() == 3)
        {
            const bool isBranch12 =
                (branch.from == 1 && branch.to == 2)
                || (branch.from == 2 && branch.to == 1);

            const bool isBranch13 =
                (branch.from == 1 && branch.to == 3)
                || (branch.from == 3 && branch.to == 1);

            const bool isBranch23 =
                (branch.from == 2 && branch.to == 3)
                || (branch.from == 3 && branch.to == 2);

            if (isBranch12)
            {
                return gui::Point(
                    930.0,
                    320.0);
            }

            if (isBranch13)
            {
                return gui::Point(
                    480.0,
                    320.0);
            }

            if (isBranch23)
            {
                return gui::Point(
                    700.0,
                    570.0);
            }
        }

        return calculateGenericBranchLabelPosition(
            p1,
            p2,
            branchIndex);
    }

    void drawBranches(
        const std::vector<gui::Point>& positions) const
    {
        for (int i = 0;
            i < static_cast<int>(_branches.size());
            ++i)
        {
            const auto& branch =
                _branches[i];

            const int fromIndex =
                findBusIndexById(
                    branch.from);

            const int toIndex =
                findBusIndexById(
                    branch.to);

            if (fromIndex < 0 || toIndex < 0)
            {
                continue;
            }

            const gui::Point p1 =
                positions[fromIndex];

            const gui::Point p2 =
                positions[toIndex];

            gui::Shape::drawLine(
                p1,
                p2,
                td::ColorID::SysText,
                3.0f);

            const gui::Point labelPosition =
                calculateBranchLabelPosition(
                    branch,
                    p1,
                    p2,
                    i);

            td::String branchTitle;

            branchTitle.format(
                "Grana %d-%d",
                branch.from,
                branch.to);

            gui::DrawableString::draw(
                branchTitle,
                gui::Point(
                    labelPosition.x,
                    labelPosition.y),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);

            td::String branchParameters;

            branchParameters.format(
                "R=%.3f   X=%.3f   B=%.3f",
                branch.r,
                branch.x,
                branch.b);

            gui::DrawableString::draw(
                branchParameters,
                gui::Point(
                    labelPosition.x,
                    labelPosition.y + 23.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);
        }
    }

    gui::Point calculateBusInformationPosition(
        const Bus& bus,
        const gui::Point& position) const
    {
        if (_buses.size() == 3)
        {
            if (bus.id == 1)
            {
                return gui::Point(
                    position.x + 50.0,
                    position.y - 10.0);
            }

            if (bus.id == 2)
            {
                return gui::Point(
                    position.x + 52.0,
                    position.y - 12.0);
            }

            if (bus.id == 3)
            {
                return gui::Point(
                    position.x - 195.0,
                    position.y - 12.0);
            }
        }

        return gui::Point(
            position.x + 45.0,
            position.y - 12.0);
    }

    void drawBus(
        int busIndex,
        const gui::Point& position) const
    {
        const Bus& bus =
            _buses[busIndex];

        const double nodeRadius =
            32.0;

        gui::Shape nodeShape;

        nodeShape.createCircle(
            gui::Circle(
                position.x,
                position.y,
                nodeRadius),
            2.0f);

        nodeShape.drawFillAndWire(
            busFillColor(bus.type),
            td::ColorID::SysText,
            2.0f);

        td::String busNumber;

        busNumber.format(
            "%d",
            bus.id);

        gui::Rect numberRect(
            position.x - nodeRadius,
            position.y - 12.0,
            position.x + nodeRadius,
            position.y + 12.0);

        gui::DrawableString::draw(
            busNumber,
            numberRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);

        td::String typeText;

        typeText.format(
            "Cvor %d [%s]",
            bus.id,
            busTypeToString(bus.type));

        gui::DrawableString::draw(
            typeText,
            gui::Point(
                position.x - 55.0,
                position.y + 48.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        if (busIndex >=
            static_cast<int>(_result.voltages.size())
            || busIndex >=
            static_cast<int>(_result.angles.size()))
        {
            return;
        }

        const double angleDegrees =
            _result.angles[busIndex]
            * 180.0
            / 3.14159265358979323846;

        const gui::Point infoPosition =
            calculateBusInformationPosition(
                bus,
                position);

        td::String voltageText;

        voltageText.format(
            "V = %.4f pu",
            _result.voltages[busIndex]);

        gui::DrawableString::draw(
            voltageText,
            infoPosition,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String angleText;

        angleText.format(
            "ugao = %.2f deg",
            angleDegrees);

        gui::DrawableString::draw(
            angleText,
            gui::Point(
                infoPosition.x,
                infoPosition.y + 24.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    void drawBuses(
        const std::vector<gui::Point>& positions) const
    {
        for (int i = 0;
            i < static_cast<int>(_buses.size());
            ++i)
        {
            drawBus(
                i,
                positions[i]);
        }
    }

    void drawFooter() const
    {
        td::String footer(
            "Prikaz se automatski formira prema ucitanim podacima o cvorovima i granama.");

        gui::Rect footerRect(
            20.0,
            720.0,
            1330.0,
            750.0);

        gui::DrawableString::draw(
            footer,
            footerRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawEmptyMessage() const
    {
        td::String message(
            "Najprije pokrenite proracun, a zatim otvorite prikaz mreze.");

        gui::Rect messageRect(
            20.0,
            350.0,
            1330.0,
            390.0);

        gui::DrawableString::draw(
            message,
            messageRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void onPrimaryButtonPressed(
        const gui::InputDevice& inputDevice) override
    {
        const double newScale =
            getScale() * 1.2;

        scaleToPoint(
            newScale,
            inputDevice.getModelPoint());
    }

    void onSecondaryButtonPressed(
        const gui::InputDevice& inputDevice) override
    {
        const double newScale =
            getScale() / 1.2;

        scaleToPoint(
            newScale,
            inputDevice.getModelPoint());
    }

    bool onZoom(
        const gui::InputDevice& inputDevice) override
    {
        const double newScale =
            getScale() * inputDevice.getScale();

        scaleToPoint(
            newScale,
            inputDevice.getModelPoint());

        return true;
    }

    void onDraw(
        const gui::Rect& rect) override
    {
        drawBackground();
        drawTitle();

        if (!_hasData || _buses.empty())
        {
            drawEmptyMessage();
            return;
        }

        std::vector<gui::Point> positions;

        calculateBusPositions(positions);

        drawLegend();
        drawCalculationInfo();
        drawBranches(positions);
        drawBuses(positions);
        drawFooter();
    }
};