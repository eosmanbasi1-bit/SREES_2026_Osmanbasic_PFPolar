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

#include <complex>
#include <fstream>
#include <string>
#include <vector>

#ifndef PROJECT_SOURCE_DIR
#define PROJECT_SOURCE_DIR "."
#endif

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

    void appendSeparator(td::String& text) const
    {
        text += "\n============================================================\n\n";
    }

    void appendMatrixImplementation(td::String& resultText) const
    {
        resultText += "MATRIX IMPLEMENTATION\n\n";

        resultText += "This project uses natID matrix structures in the numerical part of the algorithm.\n\n";

        resultText += "Used matrices and vectors:\n";
        resultText += "  Ybus matrix             -> natID sparse complex matrix is created in YBusBuilder\n";
        resultText += "  Jacobian matrix J       -> natID dense::DblMatrix\n";
        resultText += "  Mismatch vector         -> natID dense::DblMatrix\n";
        resultText += "  Correction vector dx    -> natID dense::DblMatrix\n";
        resultText += "  Linear system solution  -> natID dense solver, equation J * dx = mismatch\n\n";

        resultText += "Ordinary C++ containers are used only for non-matrix data such as buses, branches and result lists.\n";
    }

    void appendNetworkTopology(
        td::String& resultText,
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches) const
    {
        resultText += "NETWORK TOPOLOGY\n\n";

        resultText += "Buses:\n";

        for (const auto& bus : buses)
        {
            td::String line;
            line.format(
                "  Bus %d [%s]\n",
                bus.id,
                busTypeToString(bus.type));

            resultText += line;
        }

        resultText += "\nBranches:\n";

        for (const auto& branch : branches)
        {
            td::String line;
            line.format(
                "  Bus %d  <---->  Bus %d     R = %.6f, X = %.6f, B = %.6f\n",
                branch.from,
                branch.to,
                branch.r,
                branch.x,
                branch.b);

            resultText += line;
        }

        resultText += "\nConnection list:\n";

        for (const auto& bus : buses)
        {
            td::String line;
            line.format("  Bus %d is connected to: ", bus.id);
            resultText += line;

            bool hasConnection = false;

            for (const auto& branch : branches)
            {
                if (branch.from == bus.id)
                {
                    td::String neighborText;
                    neighborText.format("Bus %d  ", branch.to);
                    resultText += neighborText;
                    hasConnection = true;
                }
                else if (branch.to == bus.id)
                {
                    td::String neighborText;
                    neighborText.format("Bus %d  ", branch.from);
                    resultText += neighborText;
                    hasConnection = true;
                }
            }

            if (!hasConnection)
            {
                resultText += "none";
            }

            resultText += "\n";
        }

        resultText += "\nThis topology is generated automatically from data/branch.txt.\n";
    }

    void appendInputBuses(
        td::String& resultText,
        const std::vector<Bus>& buses) const
    {
        resultText += "INPUT BUSES\n\n";

        resultText += "Bus   Type     V [pu]       Angle [rad]      Pg          Qg          Pl          Ql\n";
        resultText += "----------------------------------------------------------------------------------\n";

        for (const auto& bus : buses)
        {
            td::String line;
            line.format(
                "%-5d %-8s %-12.6f %-16.6f %-11.6f %-11.6f %-11.6f %-11.6f\n",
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
    }

    void appendInputBranches(
        td::String& resultText,
        const std::vector<Branch>& branches) const
    {
        resultText += "INPUT BRANCHES\n\n";

        resultText += "From   To     R             X             B\n";
        resultText += "------------------------------------------------\n";

        for (const auto& branch : branches)
        {
            td::String line;
            line.format(
                "%-6d %-6d %-13.6f %-13.6f %-13.6f\n",
                branch.from,
                branch.to,
                branch.r,
                branch.x,
                branch.b);

            resultText += line;
        }
    }

    void appendYBusMatrix(
        td::String& resultText,
        const std::vector<std::vector<std::complex<double>>>& yBus) const
    {
        resultText += "YBUS MATRIX\n\n";

        resultText += "The following printed matrix represents the admittance values used in the calculation.\n";
        resultText += "A natID sparse complex Ybus matrix is also formed in YBusBuilder.\n\n";

        for (int i = 0; i < static_cast<int>(yBus.size()); ++i)
        {
            td::String rowText;
            rowText.format("Row %d:\n", i + 1);
            resultText += rowText;

            for (int j = 0; j < static_cast<int>(yBus[i].size()); ++j)
            {
                td::String valueText;
                valueText.format(
                    "  Y(%d,%d) = %.6f %+.6fj\n",
                    i + 1,
                    j + 1,
                    yBus[i][j].real(),
                    yBus[i][j].imag());

                resultText += valueText;
            }

            resultText += "\n";
        }
    }

    void appendPowerFlowResult(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        td::String summaryText;
        summaryText.format(
            "POWER FLOW RESULT\n\nConverged: %d\nIterations: %d\nMax mismatch: %.12g\n",
            result.converged ? 1 : 0,
            result.iterations,
            result.maxMismatch);

        resultText += summaryText;
    }

    void appendFinalVoltages(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        resultText += "FINAL BUS VOLTAGES\n\n";

        resultText += "Bus   V [pu]        Angle [deg]\n";
        resultText += "--------------------------------\n";

        for (int i = 0; i < static_cast<int>(result.voltages.size()); ++i)
        {
            const double angleDegrees =
                result.angles[i] * 180.0 / 3.14159265358979323846;

            td::String line;
            line.format(
                "%-5d %-13.6f %-13.6f\n",
                i + 1,
                result.voltages[i],
                angleDegrees);

            resultText += line;
        }
    }

    void appendBusPowerResults(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        resultText += "CALCULATED BUS POWERS\n\n";

        resultText += "Bus   Type     Pcalc        Qcalc        Pnet         Qnet         dP           dQ\n";
        resultText += "--------------------------------------------------------------------------------------\n";

        for (const auto& busPower : result.busPowers)
        {
            td::String line;

            line.format(
                "%-5d %-8s %-12.6f %-12.6f %-12.6f %-12.6f %-12.6g %-12.6g\n",
                busPower.busId,
                busTypeToString(busPower.busType),
                busPower.pCalc,
                busPower.qCalc,
                busPower.pNet,
                busPower.qNet,
                busPower.deltaP,
                busPower.deltaQ);

            resultText += line;
        }

        resultText += "\nMeaning:\n";
        resultText += "  Pcalc, Qcalc -> calculated active and reactive power injection at each bus\n";
        resultText += "  Pnet, Qnet   -> specified net power, calculated as generation minus load\n";
        resultText += "  dP, dQ       -> final mismatch values after Newton-Raphson convergence\n";
        resultText += "\nNote:\n";
        resultText += "  SLACK bus P and Q are not specified equations, so its dP and dQ are not used for convergence.\n";
        resultText += "  PV bus Q is not a specified equation, so its dQ is not used for convergence.\n";
    }

    void appendBranchPowerFlows(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        resultText += "BRANCH POWER FLOWS\n\n";

        resultText += "Branch      Pij          Qij          Pji          Qji          Ploss        Qloss\n";
        resultText += "--------------------------------------------------------------------------------\n";

        for (const auto& branchFlow : result.branchFlows)
        {
            td::String line;

            line.format(
                "%d-%-8d %-12.6f %-12.6f %-12.6f %-12.6f %-12.6f %-12.6f\n",
                branchFlow.from,
                branchFlow.to,
                branchFlow.pFromTo,
                branchFlow.qFromTo,
                branchFlow.pToFrom,
                branchFlow.qToFrom,
                branchFlow.pLoss,
                branchFlow.qLoss);

            resultText += line;
        }
    }

    void appendSummary(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        td::String savedInfo;
        savedInfo.format(
            "SUMMARY\n\nSaved bus results: %d\nSaved branch flows: %d\n",
            static_cast<int>(result.busPowers.size()),
            static_cast<int>(result.branchFlows.size()));

        resultText += savedInfo;
    }

    bool saveResultsToFile(
        const td::String& resultText,
        td::String& saveMessage) const
    {
        const std::string sourceResultPath =
            std::string(PROJECT_SOURCE_DIR) + "/res/power_flow_results.txt";

        std::ofstream sourceFile(sourceResultPath);

        if (sourceFile.is_open())
        {
            sourceFile << resultText.c_str();
            sourceFile.close();

            saveMessage.format(
                "Result file: %s\n",
                sourceResultPath.c_str());

            return true;
        }

        const char* runtimePath = "res/power_flow_results.txt";

        std::ofstream runtimeFile(runtimePath);

        if (runtimeFile.is_open())
        {
            runtimeFile << resultText.c_str();
            runtimeFile.close();

            saveMessage.format(
                "Result file: %s\n"
                "Note: source res folder was not available, so the file was saved in the runtime res folder.\n",
                runtimePath);

            return true;
        }

        const char* fallbackPath = "power_flow_results.txt";

        std::ofstream fallbackFile(fallbackPath);

        if (fallbackFile.is_open())
        {
            fallbackFile << resultText.c_str();
            fallbackFile.close();

            saveMessage.format(
                "Result file: %s\n"
                "Note: res folders were not available, so the fallback file was created next to the executable.\n",
                fallbackPath);

            return true;
        }

        saveMessage = "Result file: saving failed. Could not open output file.\n";
        return false;
    }

    void showValidationError(
        const std::string& validationMessage)
    {
        td::String resultText;

        resultText += "SREES 2026 - POWER FLOW IN POLAR COORDINATES\n";
        resultText += "Project: SREES_2026_Osmanbasic_PFPolar\n";
        resultText += "Input files: data/bus.txt and data/branch.txt\n";

        appendSeparator(resultText);

        resultText += "INPUT DATA ERROR\n\n";

        td::String errorLine;
        errorLine.format(
            "Validation message: %s\n",
            validationMessage.c_str());

        resultText += errorLine;

        resultText += "\nProracun nije pokrenut jer ulazni podaci nisu ispravni.\n";
        resultText += "Ispravi data/bus.txt ili data/branch.txt i ponovo klikni Run Power Flow.\n";

        _resultsTextEdit.setText(resultText);
    }

    bool onClick(gui::Button* pBtn) override
    {
        if (pBtn == &_runButton)
        {
            const auto buses = DataReader::readBuses("data/bus.txt");
            const auto branches = DataReader::readBranches("data/branch.txt");

            std::string validationMessage;

            if (!DataReader::validateInputData(buses, branches, validationMessage))
            {
                showValidationError(validationMessage);
                return true;
            }

            const auto yBus = YBusBuilder::buildDenseYBus(buses, branches);

            PowerFlowSolver solver;
            const auto result = solver.solve(buses, branches);

            td::String resultText;

            resultText += "SREES 2026 - POWER FLOW IN POLAR COORDINATES\n";
            resultText += "Project: SREES_2026_Osmanbasic_PFPolar\n";
            resultText += "Method: Newton-Raphson\n";
            resultText += "State variables: voltage angles and voltage magnitudes\n";
            resultText += "Input files: data/bus.txt and data/branch.txt\n";
            resultText += "Input data are changed by editing the text files, not by changing the C++ source code.\n";

            appendSeparator(resultText);

            appendMatrixImplementation(resultText);

            appendSeparator(resultText);

            appendNetworkTopology(resultText, buses, branches);

            appendSeparator(resultText);

            appendInputBuses(resultText, buses);

            appendSeparator(resultText);

            appendInputBranches(resultText, branches);

            appendSeparator(resultText);

            appendYBusMatrix(resultText, yBus);

            appendSeparator(resultText);

            appendPowerFlowResult(resultText, result);

            appendSeparator(resultText);

            appendFinalVoltages(resultText, result);

            appendSeparator(resultText);

            appendBusPowerResults(resultText, result);

            appendSeparator(resultText);

            appendBranchPowerFlows(resultText, result);

            appendSeparator(resultText);

            appendSummary(resultText, result);

            appendSeparator(resultText);

            td::String saveMessage;
            saveResultsToFile(resultText, saveMessage);

            resultText += "OUTPUT FILE\n\n";
            resultText += saveMessage;

            _resultsTextEdit.setText(resultText);

            return true;
        }

        return false;
    }
};