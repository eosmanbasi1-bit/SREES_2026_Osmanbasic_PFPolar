#pragma once

#include "PowerFlowSolver.h"

#include <gui/Canvas.h>
#include <gui/Shape.h>
#include <gui/DrawableString.h>
#include <gui/Font.h>

#include <td/String.h>
#include <td/ColorID.h>

#include <algorithm>
#include <cmath>
#include <vector>

class VoltageProfileView : public gui::Canvas
{
protected:
    PowerFlowResult _result;
    bool _hasData = false;

public:
    VoltageProfileView()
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
        modelSize.width = 1100.0;
        modelSize.height = 650.0;

        return true;
    }

    void setResult(
        const PowerFlowResult& result)
    {
        _result = result;
        _hasData = true;
    }

protected:
    void drawBackground() const
    {
        gui::Rect backgroundRect(
            0.0,
            0.0,
            1100.0,
            650.0);

        gui::Shape::drawRect(
            backgroundRect,
            td::ColorID::SysCtrlBack);

        gui::Rect borderRect(
            15.0,
            15.0,
            1085.0,
            635.0);

        gui::Shape::drawRect(
            borderRect,
            td::ColorID::SysText,
            2.0f);
    }

    void drawTitle() const
    {
        gui::Rect titleRect(
            20.0,
            30.0,
            1080.0,
            60.0);

        gui::DrawableString::draw(
            td::String("Voltage profile mreze"),
            titleRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);

        gui::Rect subtitleRect(
            20.0,
            62.0,
            1080.0,
            90.0);

        gui::DrawableString::draw(
            td::String("Prikaz modula napona po cvorovima"),
            subtitleRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawEmptyMessage() const
    {
        gui::Rect messageRect(
            20.0,
            300.0,
            1080.0,
            340.0);

        gui::DrawableString::draw(
            td::String("Najprije pokrenite proracun da bi voltage profile bio dostupan."),
            messageRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawAxes(
        double left,
        double top,
        double right,
        double bottom) const
    {
        gui::Shape::drawLine(
            gui::Point(left, bottom),
            gui::Point(right, bottom),
            td::ColorID::SysText,
            2.0f);

        gui::Shape::drawLine(
            gui::Point(left, top),
            gui::Point(left, bottom),
            td::ColorID::SysText,
            2.0f);

        gui::Rect xAxisRect(
            left,
            bottom + 25.0,
            right,
            bottom + 50.0);

        gui::DrawableString::draw(
            td::String("Broj cvora"),
            xAxisRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);

        gui::Rect yAxisRect(
            40.0,
            top + 100.0,
            left - 20.0,
            top + 130.0);

        gui::DrawableString::draw(
            td::String("V [pu]"),
            yAxisRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void getVoltageRange(
        double& minVoltage,
        double& maxVoltage) const
    {
        minVoltage = _result.getVoltage(0);
        maxVoltage = _result.getVoltage(0);

        for (int i = 0;
            i < _result.numberOfBuses;
            ++i)
        {
            const double voltage =
                _result.getVoltage(i);

            minVoltage = std::min(minVoltage, voltage);
            maxVoltage = std::max(maxVoltage, voltage);
        }

        minVoltage = std::min(minVoltage, 1.0);
        maxVoltage = std::max(maxVoltage, 1.0);

        const double span =
            std::max(maxVoltage - minVoltage, 0.02);

        const double margin =
            std::max(0.01, 0.15 * span);

        minVoltage -= margin;
        maxVoltage += margin;

        minVoltage = std::max(0.0, minVoltage);
    }

    double calculateY(
        double voltage,
        double minVoltage,
        double maxVoltage,
        double top,
        double bottom) const
    {
        const double normalizedValue =
            (voltage - minVoltage)
            / (maxVoltage - minVoltage);

        return bottom
            - normalizedValue
            * (bottom - top);
    }

    double calculateX(
        int index,
        int numberOfValues,
        double left,
        double right) const
    {
        if (numberOfValues <= 1)
        {
            return (left + right) / 2.0;
        }

        return left
            + static_cast<double>(index)
            * (right - left)
            / static_cast<double>(numberOfValues - 1);
    }

    void drawGridAndYLabels(
        double left,
        double top,
        double right,
        double bottom,
        double minVoltage,
        double maxVoltage) const
    {
        const int numberOfHorizontalLines = 5;

        for (int i = 0; i <= numberOfHorizontalLines; ++i)
        {
            const double ratio =
                static_cast<double>(i)
                / static_cast<double>(numberOfHorizontalLines);

            const double y =
                bottom - ratio * (bottom - top);

            gui::Shape::drawLine(
                gui::Point(left, y),
                gui::Point(right, y),
                td::ColorID::SysText,
                1.0f,
                td::LinePattern::Dot);

            const double voltage =
                minVoltage
                + ratio * (maxVoltage - minVoltage);

            td::String label;

            label.format(
                "%.3f",
                voltage);

            gui::DrawableString::draw(
                label,
                gui::Point(left - 62.0, y - 8.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);
        }
    }

    void drawReferenceLine(
        double left,
        double right,
        double top,
        double bottom,
        double minVoltage,
        double maxVoltage) const
    {
        if (1.0 < minVoltage || 1.0 > maxVoltage)
        {
            return;
        }

        const double y =
            calculateY(
                1.0,
                minVoltage,
                maxVoltage,
                top,
                bottom);

        gui::Shape::drawLine(
            gui::Point(left, y),
            gui::Point(right, y),
            td::ColorID::Green,
            1.5f,
            td::LinePattern::Dot);

        gui::DrawableString::draw(
            td::String("V = 1.0 pu"),
            gui::Point(right - 90.0, y - 20.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    void drawBusLabels(
        double left,
        double bottom,
        double right,
        int numberOfValues) const
    {
        for (int i = 0; i < numberOfValues; ++i)
        {
            const double x =
                calculateX(
                    i,
                    numberOfValues,
                    left,
                    right);

            gui::Shape::drawLine(
                gui::Point(x, bottom),
                gui::Point(x, bottom + 8.0),
                td::ColorID::SysText,
                1.0f);

            td::String label;

            label.format(
                "%d",
                i + 1);

            gui::Rect labelRect(
                x - 15.0,
                bottom + 10.0,
                x + 15.0,
                bottom + 30.0);

            gui::DrawableString::draw(
                label,
                labelRect,
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText,
                td::TextAlignment::Center,
                td::VAlignment::Center);
        }
    }

    void drawProfileLine(
        double left,
        double top,
        double right,
        double bottom,
        double minVoltage,
        double maxVoltage) const
    {
        const int numberOfValues =
            _result.numberOfBuses;

        std::vector<gui::Point> profilePoints;
        profilePoints.reserve(numberOfValues);

        for (int i = 0; i < numberOfValues; ++i)
        {
            const double x =
                calculateX(
                    i,
                    numberOfValues,
                    left,
                    right);

            const double y =
                calculateY(
                    _result.getVoltage(i),
                    minVoltage,
                    maxVoltage,
                    top,
                    bottom);

            profilePoints.emplace_back(x, y);
        }

        for (int i = 1; i < numberOfValues; ++i)
        {
            gui::Shape::drawLine(
                profilePoints[i - 1],
                profilePoints[i],
                td::ColorID::Green,
                3.0f);
        }

        for (int i = 0; i < numberOfValues; ++i)
        {
            gui::Shape pointShape;

            pointShape.createCircle(
                gui::Circle(
                    profilePoints[i].x,
                    profilePoints[i].y,
                    6.0),
                1.0f);

            pointShape.drawFillAndWire(
                td::ColorID::Green,
                td::ColorID::SysText,
                1.0f);

            td::String valueText;

            valueText.format(
                "%.4f",
                _result.getVoltage(i));

            gui::DrawableString::draw(
                valueText,
                gui::Point(
                    profilePoints[i].x - 24.0,
                    profilePoints[i].y - 28.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);
        }
    }

    void drawSummary() const
    {
        int minBus = 0;
        int maxBus = 0;

        double minVoltage =
            _result.getVoltage(0);

        double maxVoltage =
            _result.getVoltage(0);

        for (int i = 1;
            i < _result.numberOfBuses;
            ++i)
        {
            const double voltage =
                _result.getVoltage(i);

            if (voltage < minVoltage)
            {
                minVoltage = voltage;
                minBus = i;
            }

            if (voltage > maxVoltage)
            {
                maxVoltage = voltage;
                maxBus = i;
            }
        }

        minBus += 1;
        maxBus += 1;

        gui::Rect summaryRect(
            820.0,
            140.0,
            1050.0,
            345.0);

        gui::Shape::drawRect(
            summaryRect,
            td::ColorID::SysText,
            1.0f);

        gui::DrawableString::draw(
            td::String("Rezime napona"),
            gui::Point(845.0, 165.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String busesText;

        busesText.format(
            "Broj cvorova: %d",
            _result.numberOfBuses);

        gui::DrawableString::draw(
            busesText,
            gui::Point(845.0, 205.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String minText;

        minText.format(
            "Vmin: %.6f pu",
            minVoltage);

        gui::DrawableString::draw(
            minText,
            gui::Point(845.0, 240.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String minBusText;

        minBusText.format(
            "Cvor Vmin: %d",
            minBus);

        gui::DrawableString::draw(
            minBusText,
            gui::Point(845.0, 267.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String maxText;

        maxText.format(
            "Vmax: %.6f pu",
            maxVoltage);

        gui::DrawableString::draw(
            maxText,
            gui::Point(845.0, 300.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String maxBusText;

        maxBusText.format(
            "Cvor Vmax: %d",
            maxBus);

        gui::DrawableString::draw(
            maxBusText,
            gui::Point(845.0, 327.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    void drawFooter() const
    {
        gui::Rect footerRect(
            20.0,
            595.0,
            1080.0,
            620.0);

        gui::DrawableString::draw(
            td::String("Profil napona prikazuje odstupanje modula napona od referentne vrijednosti 1.0 pu."),
            footerRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawProfile() const
    {
        const int numberOfValues =
            _result.numberOfBuses;

        if (numberOfValues == 0)
        {
            return;
        }

        const double left = 130.0;
        const double top = 140.0;
        const double right = 760.0;
        const double bottom = 500.0;

        double minVoltage = 0.0;
        double maxVoltage = 0.0;

        getVoltageRange(
            minVoltage,
            maxVoltage);

        gui::Rect plotRect(
            left,
            top,
            right,
            bottom);

        gui::Shape::drawRect(
            plotRect,
            td::ColorID::SysText,
            1.0f);

        drawAxes(
            left,
            top,
            right,
            bottom);

        drawGridAndYLabels(
            left,
            top,
            right,
            bottom,
            minVoltage,
            maxVoltage);

        drawReferenceLine(
            left,
            right,
            top,
            bottom,
            minVoltage,
            maxVoltage);

        drawBusLabels(
            left,
            bottom,
            right,
            numberOfValues);

        drawProfileLine(
            left,
            top,
            right,
            bottom,
            minVoltage,
            maxVoltage);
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

        if (!_hasData ||
            _result.numberOfBuses <= 0)
        {
            drawEmptyMessage();
            return;
        }

        drawProfile();
        drawSummary();
        drawFooter();
    }
};
