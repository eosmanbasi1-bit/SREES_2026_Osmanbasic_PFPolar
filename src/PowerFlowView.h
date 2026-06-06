#pragma once

#include "Bus.h"
#include "Branch.h"
#include "DataReader.h"
#include "YBusBuilder.h"
#include "PowerFlowSolver.h"

#include <gui/View.h>
#include <gui/VerticalLayout.h>
#include <gui/Label.h>
#include <gui/Button.h>
#include <gui/TextEdit.h>

#include <td/String.h>

class PowerFlowView : public gui::View
{
protected:
    gui::Label _titleLabel;
    gui::Label _descriptionLabel;
    gui::Button _runButton;
    gui::Label _resultsLabel;
    gui::TextEdit _resultsTextEdit;
    gui::VerticalLayout _layout;

public:
    PowerFlowView()
        : _titleLabel("SREES 2026 - Power Flow in Polar Coordinates")
        , _descriptionLabel("Klikni dugme za pokretanje Newton-Raphson proracuna.")
        , _runButton("Run Power Flow")
        , _resultsLabel("Rezultati proracuna:")
        , _layout(8)
    {
        _layout.append(_titleLabel, td::HAlignment::Center);
        _layout.append(_descriptionLabel, td::HAlignment::Center);
        _layout.appendSpace(15);
        _layout.append(_runButton, td::HAlignment::Center);
        _layout.appendSpace(15);
        _layout.append(_resultsLabel, td::HAlignment::Left);
        _layout.append(_resultsTextEdit);

        setLayout(&_layout);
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

    bool onClick(gui::Button* pBtn) override
    {
        if (pBtn == &_runButton)
        {
            const auto buses = DataReader::readBuses("data/bus.txt");
            const auto branches = DataReader::readBranches("data/branch.txt");

            const auto yBus = YBusBuilder::buildDenseYBus(buses, branches);

            PowerFlowSolver solver;
            const auto result = solver.solve(buses, branches);

            td::String resultText;

            resultText += "INPUT BUSES\n";

            for (const auto& bus : buses)
            {
                td::String line;
                line.format(
                    "Bus %d: type=%s, V=%.6f pu, angle=%.6f rad, Pg=%.6f, Qg=%.6f, Pl=%.6f, Ql=%.6f\n",
                    bus.id,
                    busTypeToString(bus.type),
                    bus.voltage,
                    bus.angle,
                    bus.pg,
                    bus.qg,
                    bus.pl,
                    bus.ql);

                resultText += line;
            }

            resultText += "\nINPUT BRANCHES\n";

            for (const auto& branch : branches)
            {
                td::String line;
                line.format(
                    "Branch %d-%d: R=%.6f, X=%.6f, B=%.6f\n",
                    branch.from,
                    branch.to,
                    branch.r,
                    branch.x,
                    branch.b);

                resultText += line;
            }

            resultText += "\nYBUS MATRIX\n";

            for (int i = 0; i < static_cast<int>(yBus.size()); ++i)
            {
                td::String rowText;
                rowText.format("Row %d: ", i + 1);
                resultText += rowText;

                for (int j = 0; j < static_cast<int>(yBus[i].size()); ++j)
                {
                    td::String valueText;
                    valueText.format(
                        "(%.6f, %.6f) ",
                        yBus[i][j].real(),
                        yBus[i][j].imag());

                    resultText += valueText;
                }

                resultText += "\n";
            }

            td::String summaryText;
            summaryText.format(
                "\nPOWER FLOW RESULT\n\nConverged: %d\nIterations: %d\nMax mismatch: %.12g\n\n",
                result.converged ? 1 : 0,
                result.iterations,
                result.maxMismatch);

            resultText += summaryText;

            resultText += "Final voltages:\n";

            for (int i = 0; i < static_cast<int>(result.voltages.size()); ++i)
            {
                const double angleDegrees =
                    result.angles[i] * 180.0 / 3.14159265358979323846;

                td::String line;
                line.format(
                    "Bus %d: V = %.6f pu, angle = %.6f deg\n",
                    i + 1,
                    result.voltages[i],
                    angleDegrees);

                resultText += line;
            }

            resultText += "\nBranch power flows:\n";

            for (const auto& branchFlow : result.branchFlows)
            {
                td::String line;

                line.format(
                    "%d-%d: Pij = %.6f, Qij = %.6f, Pji = %.6f, Qji = %.6f\n",
                    branchFlow.from,
                    branchFlow.to,
                    branchFlow.pFromTo,
                    branchFlow.qFromTo,
                    branchFlow.pToFrom,
                    branchFlow.qToFrom);

                resultText += line;

                td::String lossLine;

                lossLine.format(
                    "Loss %d-%d: Ploss = %.6f, Qloss = %.6f\n",
                    branchFlow.from,
                    branchFlow.to,
                    branchFlow.pLoss,
                    branchFlow.qLoss);

                resultText += lossLine;
            }

            td::String savedInfo;
            savedInfo.format(
                "\nSaved bus results: %d\nSaved branch flows: %d",
                static_cast<int>(result.busPowers.size()),
                static_cast<int>(result.branchFlows.size()));

            resultText += savedInfo;

            _resultsTextEdit.setText(resultText);

            return true;
        }

        return false;
    }
};