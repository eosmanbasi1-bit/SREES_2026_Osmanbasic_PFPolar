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

class ConvergenceGraphView : public gui::Canvas
{
protected:
    PowerFlowResult _result;
    bool _hasData = false;

public:
    ConvergenceGraphView()
        : gui::Canvas({
            gui::InputDevice::Event::PrimaryClicks,
            gui::InputDevice::Event::SecondaryClicks,
            gui::InputDevice::Event::Zoom
            })
    {
    }

    bool getModelSize(gui::Size& modelSize) const override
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
    double getSafeMismatch(
        double value) const
    {
        return std::max(value, 1e-15);
    }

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
            td::String("Graf konvergencije Newton-Raphson metode"),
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
            td::String("Prikaz maksimalnog odstupanja po iteracijama na logaritamskoj skali"),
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
            td::String("Najprije pokrenite proracun da bi graf konvergencije bio dostupan."),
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
            td::String("Iteracija"),
            xAxisRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);

        gui::Rect yAxisRect(
            30.0,
            top + 100.0,
            left - 20.0,
            top + 130.0);

        gui::DrawableString::draw(
            td::String("log10(max odstupanje)"),
            yAxisRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawGridAndLabels(
        double left,
        double top,
        double right,
        double bottom,
        double minLogValue,
        double maxLogValue) const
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

            const double logValue =
                minLogValue
                + ratio * (maxLogValue - minLogValue);

            td::String label;

            label.format(
                "1e%.1f",
                logValue);

            gui::DrawableString::draw(
                label,
                gui::Point(left - 75.0, y - 8.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);
        }
    }

    void drawIterationLabels(
        double left,
        double bottom,
        double right,
        int numberOfValues) const
    {
        if (numberOfValues <= 0)
        {
            return;
        }

        for (int i = 0; i < numberOfValues; ++i)
        {
            double x = left;

            if (numberOfValues > 1)
            {
                x =
                    left
                    + static_cast<double>(i)
                    * (right - left)
                    / static_cast<double>(numberOfValues - 1);
            }
            else
            {
                x =
                    (left + right) / 2.0;
            }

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

    void drawGraphLine(
        double left,
        double top,
        double right,
        double bottom,
        double minLogValue,
        double maxLogValue) const
    {
        const int numberOfValues =
            static_cast<int>(_result.mismatchHistory.size());

        if (numberOfValues == 0)
        {
            return;
        }

        std::vector<gui::Point> graphPoints;
        graphPoints.reserve(numberOfValues);

        for (int i = 0; i < numberOfValues; ++i)
        {
            const double mismatch =
                getSafeMismatch(
                    _result.mismatchHistory[i]);

            const double logValue =
                std::log10(mismatch);

            const double normalizedValue =
                (logValue - minLogValue)
                / (maxLogValue - minLogValue);

            double x = left;

            if (numberOfValues > 1)
            {
                x =
                    left
                    + static_cast<double>(i)
                    * (right - left)
                    / static_cast<double>(numberOfValues - 1);
            }
            else
            {
                x =
                    (left + right) / 2.0;
            }

            const double y =
                bottom
                - normalizedValue
                * (bottom - top);

            graphPoints.emplace_back(
                x,
                y);
        }

        for (int i = 1; i < numberOfValues; ++i)
        {
            gui::Shape::drawLine(
                graphPoints[i - 1],
                graphPoints[i],
                td::ColorID::Green,
                3.0f);
        }

        for (int i = 0; i < numberOfValues; ++i)
        {
            gui::Shape pointShape;

            pointShape.createCircle(
                gui::Circle(
                    graphPoints[i].x,
                    graphPoints[i].y,
                    6.0),
                1.0f);

            pointShape.drawFillAndWire(
                td::ColorID::Green,
                td::ColorID::SysText,
                1.0f);

            td::String valueText;

            valueText.format(
                "%.2e",
                _result.mismatchHistory[i]);

            gui::DrawableString::draw(
                valueText,
                gui::Point(
                    graphPoints[i].x - 30.0,
                    graphPoints[i].y - 28.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);
        }
    }

    void drawResultSummary() const
    {
        gui::Rect summaryRect(
            820.0,
            140.0,
            1050.0,
            325.0);

        gui::Shape::drawRect(
            summaryRect,
            td::ColorID::SysText,
            1.0f);

        gui::DrawableString::draw(
            td::String("Rezime"),
            gui::Point(845.0, 165.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String convergenceText;

        convergenceText.format(
            "Konvergencija: %s",
            _result.converged ? "DA" : "NE");

        gui::DrawableString::draw(
            convergenceText,
            gui::Point(845.0, 205.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String iterationsText;

        iterationsText.format(
            "Iteracije: %d",
            _result.iterations);

        gui::DrawableString::draw(
            iterationsText,
            gui::Point(845.0, 235.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String toleranceText;

        toleranceText.format(
            "Epsilon: %.2e",
            _result.toleranceUsed);

        gui::DrawableString::draw(
            toleranceText,
            gui::Point(845.0, 265.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        td::String mismatchText;

        mismatchText.format(
            "Koncano: %.2e",
            _result.maxMismatch);

        gui::DrawableString::draw(
            mismatchText,
            gui::Point(845.0, 295.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);
    }

    void drawHistoryTable() const
    {
        gui::Rect tableRect(
            820.0,
            350.0,
            1050.0,
            555.0);

        gui::Shape::drawRect(
            tableRect,
            td::ColorID::SysText,
            1.0f);

        gui::DrawableString::draw(
            td::String("Vrijednosti po iteracijama"),
            gui::Point(842.0, 375.0),
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText);

        const int numberOfValues =
            static_cast<int>(_result.mismatchHistory.size());

        for (int i = 0; i < numberOfValues; ++i)
        {
            td::String line;

            line.format(
                "%d. iteracija: %.3e",
                i + 1,
                _result.mismatchHistory[i]);

            gui::DrawableString::draw(
                line,
                gui::Point(
                    842.0,
                    410.0 + i * 26.0),
                gui::Font::ID::SystemNormal,
                td::ColorID::SysText);
        }
    }

    void drawFooter() const
    {
        gui::Rect footerRect(
            20.0,
            595.0,
            1080.0,
            620.0);

        gui::DrawableString::draw(
            td::String("Manje vrijednosti maksimalnog odstupanja znace da je rjesenje blize konvergenciji."),
            footerRect,
            gui::Font::ID::SystemNormal,
            td::ColorID::SysText,
            td::TextAlignment::Center,
            td::VAlignment::Center);
    }

    void drawGraph() const
    {
        const int numberOfValues =
            static_cast<int>(_result.mismatchHistory.size());

        if (numberOfValues == 0)
        {
            return;
        }

        const double left = 130.0;
        const double top = 140.0;
        const double right = 760.0;
        const double bottom = 500.0;

        double minLogValue =
            std::log10(
                getSafeMismatch(
                    _result.mismatchHistory.front()));

        double maxLogValue =
            minLogValue;

        for (const auto mismatch :
            _result.mismatchHistory)
        {
            const double logValue =
                std::log10(
                    getSafeMismatch(mismatch));

            minLogValue =
                std::min(
                    minLogValue,
                    logValue);

            maxLogValue =
                std::max(
                    maxLogValue,
                    logValue);
        }

        minLogValue -= 0.5;
        maxLogValue += 0.5;

        if (std::abs(maxLogValue - minLogValue) < 1e-9)
        {
            minLogValue -= 1.0;
            maxLogValue += 1.0;
        }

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

        drawGridAndLabels(
            left,
            top,
            right,
            bottom,
            minLogValue,
            maxLogValue);

        drawIterationLabels(
            left,
            bottom,
            right,
            numberOfValues);

        drawGraphLine(
            left,
            top,
            right,
            bottom,
            minLogValue,
            maxLogValue);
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
            _result.mismatchHistory.empty())
        {
            drawEmptyMessage();
            return;
        }

        drawGraph();
        drawResultSummary();
        drawHistoryTable();
        drawFooter();
    }
};