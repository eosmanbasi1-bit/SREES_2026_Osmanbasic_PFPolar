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
        modelSize.width = 1000.0;
        modelSize.height = 360.0;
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

    void toolbarZoomIn()
    {
        const double oldScale = getScale();
        const double newScale = oldScale * 1.2;
        setScale(newScale);
    }

    void toolbarZoomOut()
    {
        const double oldScale = getScale();
        const double newScale = oldScale / 1.2;
        setScale(newScale);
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
        const int numberOfBuses = static_cast<int>(_buses.size());

        positions.clear();
        positions.resize(numberOfBuses);

        if (numberOfBuses == 0)
        {
            return;
        }

        const double centerX = 500.0;
        const double centerY = 190.0;
        const double radius = 105.0;
        const double pi = 3.14159265358979323846;

        for (int i = 0; i < numberOfBuses; ++i)
        {
            const double angle =
                -pi / 2.0 +
                2.0 * pi * static_cast<double>(i) / static_cast<double>(numberOfBuses);

            positions[i] = gui::Point(
                centerX + radius * std::cos(angle),
                centerY + radius * std::sin(angle));
        }
    }

    void drawBackground() const
    {
        gui::Rect backgroundRect(0.0, 0.0, 1000.0, 360.0);

        gui::Shape::drawRect(
            backgroundRect,
            td::ColorID::SysCtrlBack);

        gui::Rect borderRect(8.0, 8.0, 992.0, 352.0);

        gui::Shape::drawRect(
            borderRect,
            td::ColorID::SysText,
            1.0f);
    }

    void drawTitle() const
    {
        td::String title("Network diagram - generated from bus.txt and branch.txt");

        gui::Rect titleRect(20.0, 15.0, 980.0, 42.0);

        gui::DrawableString::draw(
            title,
            titleRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawEmptyMessage() const
    {
        td::String message("Click Run Power Flow to draw the network.");

        gui::Rect messageRect(20.0, 155.0, 980.0, 190.0);

        gui::DrawableString::draw(
            message,
            messageRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawBranches(
        const std::vector<gui::Point>& positions) const
    {
        for (const auto& branch : _branches)
        {
            const int fromIndex = findBusIndexById(branch.from);
            const int toIndex = findBusIndexById(branch.to);

            if (fromIndex < 0 || toIndex < 0)
            {
                continue;
            }

            const gui::Point p1 = positions[fromIndex];
            const gui::Point p2 = positions[toIndex];

            gui::Shape::drawLine(
                p1,
                p2,
                td::ColorID::SysText,
                2.0f);

            const double midX = (p1.x + p2.x) / 2.0;
            const double midY = (p1.y + p2.y) / 2.0;

            td::String branchText;
            branchText.format("%d-%d", branch.from, branch.to);

            gui::DrawableString::draw(
                branchText,
                gui::Point(midX + 6.0, midY + 6.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);
        }
    }

    void drawBus(
        int busIndex,
        const gui::Point& position) const
    {
        const double nodeRadius = 25.0;

        gui::Shape circleShape;

        circleShape.createCircle(
            gui::Circle(position.x, position.y, nodeRadius),
            2.0f);

        circleShape.drawFillAndWire(
            td::ColorID::SysCtrlBack,
            td::ColorID::SysText,
            2.0f);

        td::String busNumberText;
        busNumberText.format("%d", _buses[busIndex].id);

        gui::Rect numberRect(
            position.x - nodeRadius,
            position.y - 11.0,
            position.x + nodeRadius,
            position.y + 11.0);

        gui::DrawableString::draw(
            busNumberText,
            numberRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);

        td::String typeText;
        typeText.format(
            "Bus %d [%s]",
            _buses[busIndex].id,
            busTypeToString(_buses[busIndex].type));

        gui::DrawableString::draw(
            typeText,
            gui::Point(position.x - 45.0, position.y + 35.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        if (busIndex < static_cast<int>(_result.voltages.size()) &&
            busIndex < static_cast<int>(_result.angles.size()))
        {
            const double angleDegrees =
                _result.angles[busIndex] * 180.0 / 3.14159265358979323846;

            td::String voltageText;
            voltageText.format("V=%.4f pu", _result.voltages[busIndex]);

            td::String angleText;
            angleText.format("ang=%.2f deg", angleDegrees);

            gui::DrawableString::draw(
                voltageText,
                gui::Point(position.x + 34.0, position.y - 13.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);

            gui::DrawableString::draw(
                angleText,
                gui::Point(position.x + 34.0, position.y + 7.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);
        }
    }

    void drawBuses(
        const std::vector<gui::Point>& positions) const
    {
        for (int i = 0; i < static_cast<int>(_buses.size()); ++i)
        {
            drawBus(i, positions[i]);
        }
    }

    void onPrimaryButtonPressed(const gui::InputDevice& inputDevice) override
    {
        const double oldScale = getScale();
        const double newScale = oldScale * 1.2;
        const gui::Point& modelPoint = inputDevice.getModelPoint();

        scaleToPoint(newScale, modelPoint);
    }

    void onSecondaryButtonPressed(const gui::InputDevice& inputDevice) override
    {
        const double oldScale = getScale();
        const double newScale = oldScale / 1.2;
        const gui::Point& modelPoint = inputDevice.getModelPoint();

        scaleToPoint(newScale, modelPoint);
    }

    bool onZoom(const gui::InputDevice& inputDevice) override
    {
        const gui::Point& modelPoint = inputDevice.getModelPoint();
        const double scale = inputDevice.getScale();
        const double oldScale = getScale();
        const double newScale = oldScale * scale;

        scaleToPoint(newScale, modelPoint);

        return true;
    }

    void onDraw(const gui::Rect& rect) override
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

        drawBranches(positions);
        drawBuses(positions);
    }
};