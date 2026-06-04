#pragma once

#include "Bus.h"
#include "Branch.h"
#include "DataReader.h"
#include "PowerFlowSolver.h"

#include <gui/View.h>
#include <gui/VerticalLayout.h>
#include <gui/Label.h>
#include <gui/Button.h>

#include <td/String.h>

class PowerFlowView : public gui::View
{
protected:
    gui::Label _titleLabel;
    gui::Label _descriptionLabel;
    gui::Button _runButton;
    gui::VerticalLayout _layout;

public:
    PowerFlowView()
        : _titleLabel("SREES 2026 - Power Flow in Polar Coordinates")
        , _descriptionLabel("Klikni dugme za pokretanje Newton-Raphson proracuna.")
        , _runButton("Run Power Flow")
        , _layout(8)
    {
        _layout.append(_titleLabel, td::HAlignment::Center);
        _layout.append(_descriptionLabel, td::HAlignment::Center);
        _layout.appendSpace(20);
        _layout.append(_runButton, td::HAlignment::Center);

        setLayout(&_layout);
    }

protected:
    bool onClick(gui::Button* pBtn) override
    {
        if (pBtn == &_runButton)
        {
            const auto buses = DataReader::readBuses("data/bus.txt");
            const auto branches = DataReader::readBranches("data/branch.txt");

            PowerFlowSolver solver;
            const auto result = solver.solve(buses, branches);

            td::String msgText("Power flow result");
            td::String infoText;

            infoText.format(
                "Converged: %d\nIterations: %d\nMax mismatch: %.12g\n\nSaved bus results: %d\nSaved branch flows: %d",
                result.converged ? 1 : 0,
                result.iterations,
                result.maxMismatch,
                static_cast<int>(result.busPowers.size()),
                static_cast<int>(result.branchFlows.size()));

            showAlert(msgText, infoText);

            return true;
        }

        return false;
    }
};