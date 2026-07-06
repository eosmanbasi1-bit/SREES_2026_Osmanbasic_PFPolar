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

    bool getModelSize(
        gui::Size& modelSize) const override
    {
        modelSize.width = 1700.0;
        modelSize.height = 980.0;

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
    bool isLargeNetwork() const
    {
        return _buses.size() > 6;
    }

    const char* busTypeToString(
        BusType busType) const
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

    td::ColorID busFillColor(
        BusType busType) const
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

    bool hasBusShunt(
        const Bus& bus) const
    {
        return std::abs(bus.gSh) > 1e-12
            || std::abs(bus.bSh) > 1e-12;
    }

    int findBusIndexById(
        int busId) const
    {
        for (int i = 0;
            i < static_cast<int>(_buses.size());
            ++i)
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
            Poseban raspored za trosabirnicku mrezu:

                    1
                   / \
                  3---2
        */
        if (numberOfBuses == 3)
        {
            positions[0] = gui::Point(
                990.0,
                210.0);

            positions[1] = gui::Point(
                1240.0,
                555.0);

            positions[2] = gui::Point(
                735.0,
                555.0);

            return;
        }

        const double pi =
            3.14159265358979323846;

        const double centerX = 1040.0;
        const double centerY =
            isLargeNetwork()
            ? 500.0
            : 465.0;

        const double radius =
            isLargeNetwork()
            ? 300.0
            : 260.0;

        for (int i = 0;
            i < numberOfBuses;
            ++i)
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
            1700.0,
            980.0);

        gui::Shape::drawRect(
            backgroundRect,
            td::ColorID::SysCtrlBack);

        gui::Rect outerBorder(
            15.0,
            15.0,
            1685.0,
            965.0);

        gui::Shape::drawRect(
            outerBorder,
            td::ColorID::SysText,
            2.0f);

        gui::Rect drawingArea(
            365.0,
            135.0,
            1650.0,
            855.0);

        gui::Shape::drawRect(
            drawingArea,
            td::ColorID::SysText,
            1.0f,
            td::LinePattern::Dot);
    }

    void drawTitle() const
    {
        gui::Rect titleRect(
            20.0,
            30.0,
            1680.0,
            60.0);

        gui::DrawableString::draw(
            td::String("Mreza nakon proracuna"),
            titleRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);

        td::String subtitle;

        if (isLargeNetwork())
        {
            subtitle =
                "Topologija mreze, moduli napona, transformatori i shunt elementi.";
        }
        else
        {
            subtitle =
                "Topologija mreze, tipovi cvorova, shunt elementi i konacne vrijednosti napona.";
        }

        gui::Rect subtitleRect(
            20.0,
            62.0,
            1680.0,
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
            335.0,
            395.0);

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

        gui::DrawableString::draw(
            td::String("T = transformator s tapom"),
            gui::Point(58.0, 342.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        gui::DrawableString::draw(
            td::String("|| = shunt admitansa na cvoru"),
            gui::Point(58.0, 370.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    void drawCalculationInfo() const
    {
        gui::Rect infoRect(
            35.0,
            425.0,
            335.0,
            710.0);

        gui::Shape::drawRect(
            infoRect,
            td::ColorID::SysText,
            1.0f);

        gui::DrawableString::draw(
            td::String("Rezime proracuna"),
            gui::Point(58.0, 452.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String convergenceText;

        convergenceText.format(
            "Konvergencija: %s",
            _result.converged
            ? "DA"
            : "NE");

        gui::DrawableString::draw(
            convergenceText,
            gui::Point(58.0, 492.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String iterationText;

        iterationText.format(
            "Iteracije: %d",
            _result.iterations);

        gui::DrawableString::draw(
            iterationText,
            gui::Point(58.0, 522.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String mismatchText;

        mismatchText.format(
            "Max odstupanje: %.3e",
            _result.maxMismatch);

        gui::DrawableString::draw(
            mismatchText,
            gui::Point(58.0, 552.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        gui::DrawableString::draw(
            td::String("Upravljanje prikazom:"),
            gui::Point(58.0, 605.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        gui::DrawableString::draw(
            td::String("Lijevi klik ili tockic: uvecanje"),
            gui::Point(58.0, 635.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        gui::DrawableString::draw(
            td::String("Desni klik: umanjenje"),
            gui::Point(58.0, 665.0),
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
                    1185.0,
                    355.0);
            }

            if (isBranch13)
            {
                return gui::Point(
                    680.0,
                    355.0);
            }

            if (isBranch23)
            {
                return gui::Point(
                    930.0,
                    635.0);
            }
        }

        return calculateGenericBranchLabelPosition(
            p1,
            p2,
            branchIndex);
    }

    void drawTransformerSymbol(
        const gui::Point& p1,
        const gui::Point& p2) const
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
            return;
        }

        const double normalX =
            -dy / length;

        const double normalY =
            dx / length;

        const gui::Point firstCircleCenter(
            middleX - normalX * 8.0,
            middleY - normalY * 8.0);

        const gui::Point secondCircleCenter(
            middleX + normalX * 8.0,
            middleY + normalY * 8.0);

        gui::Shape firstCircle;

        firstCircle.createCircle(
            gui::Circle(
                firstCircleCenter.x,
                firstCircleCenter.y,
                10.0),
            1.5f);

        firstCircle.drawFillAndWire(
            td::ColorID::SysCtrlBack,
            td::ColorID::SysText,
            1.5f);

        gui::Shape secondCircle;

        secondCircle.createCircle(
            gui::Circle(
                secondCircleCenter.x,
                secondCircleCenter.y,
                10.0),
            1.5f);

        secondCircle.drawFillAndWire(
            td::ColorID::SysCtrlBack,
            td::ColorID::SysText,
            1.5f);
    }

    void drawTransformerLabel(
        const Branch& branch,
        const gui::Point& p1,
        const gui::Point& p2) const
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
            return;
        }

        const double normalX =
            -dy / length;

        const double normalY =
            dx / length;

        td::String label;

        label.format(
            "T  phi=%.1f deg",
            branch.phaseShiftDegrees);

        gui::DrawableString::draw(
            label,
            gui::Point(
                middleX + normalX * 34.0 - 48.0,
                middleY + normalY * 34.0 - 10.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    void drawBusShunt(
        const Bus& bus,
        const gui::Point& position) const
    {
        if (!hasBusShunt(bus))
        {
            return;
        }

        const double centerX = 1040.0;
        const double centerY = 500.0;

        double directionX =
            position.x - centerX;

        double directionY =
            position.y - centerY;

        double directionLength =
            std::sqrt(
                directionX * directionX
                + directionY * directionY);

        if (directionLength < 1e-9)
        {
            directionX = 0.0;
            directionY = -1.0;
            directionLength = 1.0;
        }

        directionX /= directionLength;
        directionY /= directionLength;

        const double normalX =
            -directionY;

        const double normalY =
            directionX;

        const double nodeRadius =
            isLargeNetwork()
            ? 27.0
            : 32.0;

        const double lineStartDistance =
            nodeRadius + 2.0;

        const double firstPlateDistance =
            nodeRadius + 34.0;

        const double secondPlateDistance =
            nodeRadius + 45.0;

        const double lineEndDistance =
            nodeRadius + 70.0;

        const gui::Point lineStart(
            position.x + directionX * lineStartDistance,
            position.y + directionY * lineStartDistance);

        const gui::Point firstPlateCenter(
            position.x + directionX * firstPlateDistance,
            position.y + directionY * firstPlateDistance);

        const gui::Point secondPlateCenter(
            position.x + directionX * secondPlateDistance,
            position.y + directionY * secondPlateDistance);

        const gui::Point lineEnd(
            position.x + directionX * lineEndDistance,
            position.y + directionY * lineEndDistance);

        gui::Shape::drawLine(
            lineStart,
            firstPlateCenter,
            td::ColorID::SysText,
            1.5f);

        gui::Shape::drawLine(
            gui::Point(
                firstPlateCenter.x - normalX * 12.0,
                firstPlateCenter.y - normalY * 12.0),
            gui::Point(
                firstPlateCenter.x + normalX * 12.0,
                firstPlateCenter.y + normalY * 12.0),
            td::ColorID::SysText,
            2.0f);

        gui::Shape::drawLine(
            gui::Point(
                secondPlateCenter.x - normalX * 12.0,
                secondPlateCenter.y - normalY * 12.0),
            gui::Point(
                secondPlateCenter.x + normalX * 12.0,
                secondPlateCenter.y + normalY * 12.0),
            td::ColorID::SysText,
            2.0f);

        gui::Shape::drawLine(
            secondPlateCenter,
            lineEnd,
            td::ColorID::SysText,
            1.5f);

        gui::Shape::drawLine(
            gui::Point(
                lineEnd.x - normalX * 13.0,
                lineEnd.y - normalY * 13.0),
            gui::Point(
                lineEnd.x + normalX * 13.0,
                lineEnd.y + normalY * 13.0),
            td::ColorID::SysText,
            1.5f);

        gui::Shape::drawLine(
            gui::Point(
                lineEnd.x - normalX * 8.0 + directionX * 6.0,
                lineEnd.y - normalY * 8.0 + directionY * 6.0),
            gui::Point(
                lineEnd.x + normalX * 8.0 + directionX * 6.0,
                lineEnd.y + normalY * 8.0 + directionY * 6.0),
            td::ColorID::SysText,
            1.5f);

        gui::Shape::drawLine(
            gui::Point(
                lineEnd.x - normalX * 4.0 + directionX * 12.0,
                lineEnd.y - normalY * 4.0 + directionY * 12.0),
            gui::Point(
                lineEnd.x + normalX * 4.0 + directionX * 12.0,
                lineEnd.y + normalY * 4.0 + directionY * 12.0),
            td::ColorID::SysText,
            1.5f);

        td::String shuntText;

        shuntText.format(
            "Shunt G=%.3f B=%.3f",
            bus.gSh,
            bus.bSh);

        gui::DrawableString::draw(
            shuntText,
            gui::Point(
                lineEnd.x + normalX * 18.0 - 55.0,
                lineEnd.y + normalY * 18.0 - 8.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    void drawBranches(
        const std::vector<gui::Point>& positions) const
    {
        const bool largeNetwork =
            isLargeNetwork();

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
                largeNetwork
                ? 2.0f
                : 3.0f);

            if (branch.hasTransformerModel())
            {
                drawTransformerSymbol(
                    p1,
                    p2);
            }

            if (largeNetwork)
            {
                continue;
            }

            const gui::Point labelPosition =
                calculateBranchLabelPosition(
                    branch,
                    p1,
                    p2,
                    i);

            td::String branchTitle;

            if (branch.hasTransformerModel())
            {
                branchTitle.format(
                    "Transformator %d-%d",
                    branch.from,
                    branch.to);
            }
            else
            {
                branchTitle.format(
                    "Grana %d-%d",
                    branch.from,
                    branch.to);
            }

            gui::DrawableString::draw(
                branchTitle,
                gui::Point(
                    labelPosition.x,
                    labelPosition.y),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);

            td::String branchParameters;

            if (branch.hasTransformerModel())
            {
                branchParameters.format(
                    "R=%.3f  X=%.3f  a=%.3f",
                    branch.r,
                    branch.x,
                    branch.tapMagnitude);
            }
            else
            {
                branchParameters.format(
                    "R=%.3f  X=%.3f  B=%.3f",
                    branch.r,
                    branch.x,
                    branch.b);
            }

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
                    position.x + 55.0,
                    position.y - 15.0);
            }

            if (bus.id == 2)
            {
                return gui::Point(
                    position.x + 55.0,
                    position.y - 15.0);
            }

            if (bus.id == 3)
            {
                return gui::Point(
                    position.x - 195.0,
                    position.y - 15.0);
            }
        }

        if (!isLargeNetwork())
        {
            return gui::Point(
                position.x + 48.0,
                position.y - 15.0);
        }

        const double centerX = 1040.0;
        const double centerY = 500.0;

        const double dx =
            position.x - centerX;

        const double dy =
            position.y - centerY;

        if (dy < -160.0)
        {
            return gui::Point(
                position.x - 40.0,
                position.y - 62.0);
        }

        if (dy > 160.0)
        {
            return gui::Point(
                position.x - 40.0,
                position.y + 48.0);
        }

        if (dx < -120.0)
        {
            return gui::Point(
                position.x - 150.0,
                position.y - 10.0);
        }

        return gui::Point(
            position.x + 38.0,
            position.y - 10.0);
    }

    void drawBus(
        int busIndex,
        const gui::Point& position) const
    {
        const Bus& bus =
            _buses[busIndex];

        const double nodeRadius =
            isLargeNetwork()
            ? 27.0
            : 32.0;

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

        if (!isLargeNetwork())
        {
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
        }

        if (busIndex >= _result.numberOfBuses)
        {
            return;
        }

        const double angleDegrees =
            _result.getAngle(busIndex)
            * 180.0
            / 3.14159265358979323846;

        const gui::Point infoPosition =
            calculateBusInformationPosition(
                bus,
                position);

        td::String voltageText;

        voltageText.format(
            "V = %.4f pu",
            _result.getVoltage(busIndex));

        gui::DrawableString::draw(
            voltageText,
            infoPosition,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        if (!isLargeNetwork())
        {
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

            drawBusShunt(
                _buses[i],
                positions[i]);
        }
    }

    void drawFooter() const
    {
        td::String footer;

        if (isLargeNetwork())
        {
            footer =
                "Prikaz ukljucuje topologiju, transformatore i shunt admitanse na cvorovima.";
        }
        else
        {
            footer =
                "Prikaz se automatski formira prema ucitanim podacima o cvorovima i granama.";
        }

        gui::Rect footerRect(
            20.0,
            895.0,
            1680.0,
            930.0);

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
        gui::Rect messageRect(
            20.0,
            420.0,
            1680.0,
            470.0);

        gui::DrawableString::draw(
            td::String(
                "Najprije pokrenite proracun, a zatim otvorite prikaz mreze."),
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

        calculateBusPositions(
            positions);

        drawLegend();
        drawCalculationInfo();
        drawBranches(positions);
        drawBuses(positions);
        drawFooter();
    }
};