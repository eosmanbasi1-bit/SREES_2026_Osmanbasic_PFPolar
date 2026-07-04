#pragma once

#include "Bus.h"
#include "Branch.h"
#include "DataReader.h"
#include "YBusBuilder.h"
#include "PowerFlowSolver.h"
#include "PowerFlowSettings.h"
#include "NetworkDiagramExporter.h"
#include "NetworkDiagramWindow.h"

#include <gui/View.h>
#include <gui/Label.h>
#include <gui/LineEdit.h>
#include <gui/CheckBox.h>
#include <gui/Button.h>
#include <gui/TextEdit.h>
#include <gui/GridLayout.h>
#include <gui/GridComposer.h>
#include <gui/HorizontalLayout.h>

#include <td/String.h>

#include <cmath>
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

    gui::Label _busFileLabel;
    gui::LineEdit _busFileEdit;

    gui::Label _branchFileLabel;
    gui::LineEdit _branchFileEdit;

    gui::Label _toleranceLabel;
    gui::LineEdit _toleranceEdit;

    gui::Label _maxIterationsLabel;
    gui::LineEdit _maxIterationsEdit;

    gui::CheckBox _autoOpenCanvasCheckBox;
    gui::CheckBox _saveSvgCheckBox;

    gui::Button _resetButton;
    gui::Button _clearButton;
    gui::Button _showNetworkButton;
    gui::Button _saveSvgButton;
    gui::Button _runButton;

    gui::HorizontalLayout _buttonLayout;

    gui::Label _statusLabel;
    gui::TextEdit _resultsTextEdit;

    gui::GridLayout _gridLayout;

    std::vector<Bus> _lastBuses;
    std::vector<Branch> _lastBranches;
    PowerFlowResult _lastResult;
    bool _hasSolvedResult = false;

public:
    PowerFlowView()
        : _titleLabel("Tokovi snaga u polarnim koordinatama")
        , _descriptionLabel("Newton-Raphson metoda | natID dense i sparse matrice")
        , _busFileLabel("Datoteka cvorova:")
        , _branchFileLabel("Datoteka grana:")
        , _toleranceLabel("Tolerancija epsilon:")
        , _maxIterationsLabel("Maksimalan broj iteracija:")
        , _autoOpenCanvasCheckBox("Automatski otvori Canvas prikaz mreze")
        , _saveSvgCheckBox("Sacuvaj SVG dijagram mreze")
        , _resetButton("Vrati pocetne")
        , _clearButton("Ocisti rezultate")
        , _showNetworkButton("Otvori mrezu")
        , _saveSvgButton("Generisi SVG")
        , _runButton("Pokreni proracun")
        , _buttonLayout(6)
        , _statusLabel("Status: aplikacija je spremna za pokretanje proracuna.")
        , _gridLayout(9, 4)
    {
        _busFileEdit.setToolTip(
            "Relativna ili apsolutna putanja do fajla sa podacima o cvorovima.");

        _branchFileEdit.setToolTip(
            "Relativna ili apsolutna putanja do fajla sa podacima o granama.");

        _toleranceEdit.setToolTip(
            "Pozitivna vrijednost epsilon. Newton-Raphson staje kada je maksimalno odstupanje manje od ove vrijednosti.");

        _maxIterationsEdit.setToolTip(
            "Najveci dozvoljeni broj Newton-Raphson iteracija.");

        _resetButton.setType(
            gui::Button::Type::Default);

        _clearButton.setType(
            gui::Button::Type::Destructive);

        _showNetworkButton.setType(
            gui::Button::Type::Constructive);

        _saveSvgButton.setType(
            gui::Button::Type::Constructive);

        _runButton.setAsDefault();

        _runButton.setType(
            gui::Button::Type::Constructive);

        _buttonLayout
            << _resetButton
            << _clearButton;

        _buttonLayout.appendSpacer();

        _buttonLayout
            << _showNetworkButton
            << _saveSvgButton
            << _runButton;

        gui::GridComposer gridComposer(
            _gridLayout);

        gridComposer.appendRow(
            _titleLabel,
            0);

        gridComposer.appendRow(
            _descriptionLabel,
            0);

        gridComposer.appendRow(
            _busFileLabel)
            << _busFileEdit
            << _branchFileLabel
            << _branchFileEdit;

        gridComposer.appendRow(
            _toleranceLabel)
            << _toleranceEdit
            << _maxIterationsLabel
            << _maxIterationsEdit;

        gridComposer.appendRow(
            _autoOpenCanvasCheckBox,
            0);

        gridComposer.appendRow(
            _saveSvgCheckBox,
            0);

        gridComposer.appendRow(
            _buttonLayout,
            0);

        gridComposer.appendRow(
            _statusLabel,
            0);

        gridComposer.appendRow(
            _resultsTextEdit,
            0);

        setLayout(&_gridLayout);

        setDefaultConfiguration();
        showStartMessage();
    }

protected:
    void setDefaultConfiguration()
    {
        _busFileEdit.setText("data/bus.txt");
        _branchFileEdit.setText("data/branch.txt");

        _toleranceEdit.setText("0.000001");
        _maxIterationsEdit.setText("20");

        _autoOpenCanvasCheckBox.setChecked(
            true,
            false);

        _saveSvgCheckBox.setChecked(
            true,
            false);
    }

    void showStartMessage()
    {
        td::String text;

        text += "TOKOVI SNAGA U POLARNIM KOORDINATAMA\n\n";

        text += "1. Provjerite putanje do ulaznih fajlova.\n";
        text += "2. Postavite epsilon i maksimalan broj iteracija.\n";
        text += "3. Odaberite Canvas prikaz i SVG izlaz po potrebi.\n";
        text += "4. Kliknite 'Pokreni proracun'.\n\n";

        text += "Napomena:\n";
        text += "  Epsilon predstavlja maksimalno dozvoljeno odstupanje snaga pri zavrsetku Newton-Raphson iteracija.\n";
        text += "  Manji epsilon daje strozi kriterij konvergencije, ali moze zahtijevati vise iteracija.\n";
        text += "  Proracun koristi polarne velicine: modul napona V i ugao napona delta.\n";

        _resultsTextEdit.setText(text);
    }

    std::string getLineEditText(
        const gui::LineEdit& lineEdit) const
    {
        td::String text =
            lineEdit.getText();

        return trim(text.c_str());
    }

    std::string trim(
        const std::string& text) const
    {
        const std::size_t first =
            text.find_first_not_of(
                " \t\r\n");

        if (first == std::string::npos)
        {
            return "";
        }

        const std::size_t last =
            text.find_last_not_of(
                " \t\r\n");

        return text.substr(
            first,
            last - first + 1);
    }

    bool parsePositiveDouble(
        const std::string& text,
        double& value) const
    {
        try
        {
            std::size_t consumedCharacters =
                0;

            value = std::stod(
                text,
                &consumedCharacters);

            if (consumedCharacters != text.size())
            {
                return false;
            }

            return value > 0.0
                && std::isfinite(value);
        }
        catch (...)
        {
            return false;
        }
    }

    bool parsePositiveInteger(
        const std::string& text,
        int& value) const
    {
        try
        {
            std::size_t consumedCharacters =
                0;

            value = std::stoi(
                text,
                &consumedCharacters);

            if (consumedCharacters != text.size())
            {
                return false;
            }

            return value > 0;
        }
        catch (...)
        {
            return false;
        }
    }

    bool readSettings(
        std::string& busFilePath,
        std::string& branchFilePath,
        PowerFlowSettings& settings,
        std::string& errorMessage) const
    {
        busFilePath =
            getLineEditText(_busFileEdit);

        branchFilePath =
            getLineEditText(_branchFileEdit);

        const std::string toleranceText =
            getLineEditText(_toleranceEdit);

        const std::string maxIterationsText =
            getLineEditText(_maxIterationsEdit);

        if (busFilePath.empty())
        {
            errorMessage =
                "Putanja do fajla sa cvorovima nije unesena.";

            return false;
        }

        if (branchFilePath.empty())
        {
            errorMessage =
                "Putanja do fajla sa granama nije unesena.";

            return false;
        }

        if (!parsePositiveDouble(
            toleranceText,
            settings.tolerance))
        {
            errorMessage =
                "Epsilon mora biti pozitivna realna vrijednost, na primjer 0.000001.";

            return false;
        }

        if (settings.tolerance < 1e-15)
        {
            errorMessage =
                "Epsilon je premali. Minimalna dozvoljena vrijednost je 1e-15.";

            return false;
        }

        if (!parsePositiveInteger(
            maxIterationsText,
            settings.maxIterations))
        {
            errorMessage =
                "Maksimalan broj iteracija mora biti pozitivan cijeli broj.";

            return false;
        }

        if (settings.maxIterations > 1000)
        {
            errorMessage =
                "Maksimalan broj iteracija je ogranicen na 1000.";

            return false;
        }

        return true;
    }

    const char* busTypeToString(
        BusType type) const
    {
        if (type == BusType::Slack)
        {
            return "SLACK";
        }

        if (type == BusType::PV)
        {
            return "PV";
        }

        if (type == BusType::PQ)
        {
            return "PQ";
        }

        return "UNKNOWN";
    }

    void appendSeparator(
        td::String& text) const
    {
        text += "\n============================================================\n\n";
    }

    void appendSummary(
        td::String& text,
        const PowerFlowResult& result,
        const PowerFlowSettings& settings,
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches) const
    {
        text += "REZIME PRORACUNA\n\n";

        td::String summary;

        summary.format(
            "Status konvergencije:       %s\n"
            "Broj iteracija:             %d / %d\n"
            "Maksimalno odstupanje:       %.12g\n"
            "Koristeni epsilon:           %.12g\n"
            "Broj cvorova:               %d\n"
            "Broj grana:                 %d\n",
            result.converged
            ? "KONVERGIRAO"
            : "NIJE KONVERGIRAO",
            result.iterations,
            settings.maxIterations,
            result.maxMismatch,
            settings.tolerance,
            static_cast<int>(buses.size()),
            static_cast<int>(branches.size()));

        text += summary;
    }

    void appendFinalVoltages(
        td::String& text,
        const PowerFlowResult& result) const
    {
        text += "KONACNI NAPONI PO CVOROVIMA\n\n";
        text += "Cvor  V [pu]        Ugao [stepeni]\n";
        text += "----------------------------------\n";

        for (int i = 0;
            i < static_cast<int>(result.voltages.size());
            ++i)
        {
            const double angleDegrees =
                result.angles[i]
                * 180.0
                / 3.14159265358979323846;

            td::String line;

            line.format(
                "%-5d %-13.6f %-13.6f\n",
                i + 1,
                result.voltages[i],
                angleDegrees);

            text += line;
        }
    }

    void appendBusPowers(
        td::String& text,
        const PowerFlowResult& result) const
    {
        text += "IZRACUNATE SNAGE PO CVOROVIMA\n\n";
        text += "Cvor  Tip      Pcalc        Qcalc        Pnet         Qnet         dP           dQ\n";
        text += "--------------------------------------------------------------------------------------\n";

        for (const auto& busPower :
            result.busPowers)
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

            text += line;
        }
    }

    void appendBranchFlows(
        td::String& text,
        const PowerFlowResult& result) const
    {
        text += "TOKOVI SNAGA PO GRANAMA\n\n";
        text += "Grana       Pij          Qij          Pji          Qji          Pgub        Qgub\n";
        text += "--------------------------------------------------------------------------------\n";

        for (const auto& branchFlow :
            result.branchFlows)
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

            text += line;
        }
    }

    void appendYBus(
        td::String& text,
        YBusBuilder::YBusData& yBusData) const
    {
        text += "YBUS MATRICA\n\n";
        text += "Ybus = G + jB\n\n";

        auto gManipulator =
            yBusData.gMatrix.getManipulator();

        auto bManipulator =
            yBusData.bMatrix.getManipulator();

        for (int i = 0;
            i < yBusData.numberOfBuses;
            ++i)
        {
            for (int j = 0;
                j < yBusData.numberOfBuses;
                ++j)
            {
                td::String element;

                element.format(
                    "Y(%d,%d) = %.6f %+.6fj\n",
                    i + 1,
                    j + 1,
                    gManipulator(i, j),
                    bManipulator(i, j));

                text += element;
            }

            text += "\n";
        }
    }

    void appendInputData(
        td::String& text,
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches) const
    {
        text += "ULAZNI PODACI\n\n";
        text += "Cvorovi:\n";

        for (const auto& bus : buses)
        {
            td::String line;

            line.format(
                "  Cvor %d [%s]: V=%.6f, ugao=%.6f rad, Pg=%.6f, Qg=%.6f, Pl=%.6f, Ql=%.6f\n",
                bus.id,
                busTypeToString(bus.type),
                bus.voltage,
                bus.angle,
                bus.pg,
                bus.qg,
                bus.pl,
                bus.ql);

            text += line;
        }

        text += "\nGrane:\n";

        for (const auto& branch : branches)
        {
            td::String line;

            line.format(
                "  Grana %d-%d: R=%.6f, X=%.6f, B=%.6f\n",
                branch.from,
                branch.to,
                branch.r,
                branch.x,
                branch.b);

            text += line;
        }
    }

    bool saveResultsToFile(
        const td::String& resultText,
        td::String& message) const
    {
        const std::string outputPath =
            std::string(PROJECT_SOURCE_DIR)
            + "/res/power_flow_results.txt";

        std::ofstream outputFile(outputPath);

        if (!outputFile.is_open())
        {
            message =
                "Fajl sa rezultatima nije mogao biti sacuvan.\n";

            return false;
        }

        outputFile << resultText.c_str();
        outputFile.close();

        message.format(
            "Fajl sa rezultatima: %s\n",
            outputPath.c_str());

        return true;
    }

    bool saveSvg(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowResult& result,
        td::String& message) const
    {
        std::string exporterMessage;

        const std::string outputPath =
            std::string(PROJECT_SOURCE_DIR)
            + "/res/network_diagram.svg";

        const bool saved =
            NetworkDiagramExporter::exportToSvg(
                buses,
                branches,
                result,
                outputPath,
                exporterMessage);

        message.format(
            "%s\n",
            exporterMessage.c_str());

        return saved;
    }

    void openNetworkDiagram()
    {
        if (!_hasSolvedResult)
        {
            _statusLabel.setTitle(
                "Status: prvo pokrenite proracun, zatim otvorite graficki prikaz.");

            return;
        }

        NetworkDiagramWindow* networkDiagramWindow =
            new NetworkDiagramWindow();

        networkDiagramWindow->setNetworkData(
            _lastBuses,
            _lastBranches,
            _lastResult);

        networkDiagramWindow->open();
        networkDiagramWindow->setFocus();
    }

    void showError(
        const std::string& errorMessage)
    {
        _statusLabel.setTitle(
            "Status: greska pri pokretanju proracuna.");

        td::String text;

        text += "GRESKA\n\n";

        td::String message;

        message.format(
            "%s\n",
            errorMessage.c_str());

        text += message;
        text += "\nProvjerite ulazne vrijednosti i pokusajte ponovo.\n";

        _resultsTextEdit.setText(text);
    }

    void runPowerFlow()
    {
        std::string busFilePath;
        std::string branchFilePath;
        std::string settingsError;

        PowerFlowSettings settings;

        if (!readSettings(
            busFilePath,
            branchFilePath,
            settings,
            settingsError))
        {
            showError(settingsError);
            return;
        }

        const auto buses =
            DataReader::readBuses(busFilePath);

        const auto branches =
            DataReader::readBranches(branchFilePath);

        std::string validationMessage;

        if (!DataReader::validateInputData(
            buses,
            branches,
            validationMessage))
        {
            showError(validationMessage);
            return;
        }

        YBusBuilder::YBusData yBusData(
            static_cast<int>(buses.size()));

        YBusBuilder::buildYBus(
            buses,
            branches,
            yBusData);

        PowerFlowSolver solver;

        const auto result =
            solver.solve(
                buses,
                branches,
                settings,
                yBusData);

        _lastBuses = buses;
        _lastBranches = branches;
        _lastResult = result;
        _hasSolvedResult = true;

        td::String resultText;

        resultText += "TOKOVI SNAGA U POLARNIM KOORDINATAMA\n";
        resultText += "Newton-Raphson metoda | natID dense i sparse matrice\n";

        appendSeparator(resultText);

        appendSummary(
            resultText,
            result,
            settings,
            buses,
            branches);

        appendSeparator(resultText);

        appendFinalVoltages(
            resultText,
            result);

        appendSeparator(resultText);

        appendBusPowers(
            resultText,
            result);

        appendSeparator(resultText);

        appendBranchFlows(
            resultText,
            result);

        appendSeparator(resultText);

        appendInputData(
            resultText,
            buses,
            branches);

        appendSeparator(resultText);

        appendYBus(
            resultText,
            yBusData);

        appendSeparator(resultText);

        td::String resultsFileMessage;

        saveResultsToFile(
            resultText,
            resultsFileMessage);

        resultText += "IZLAZNI FAJLOVI\n\n";
        resultText += resultsFileMessage;

        if (_saveSvgCheckBox.isChecked())
        {
            td::String svgMessage;

            saveSvg(
                buses,
                branches,
                result,
                svgMessage);

            resultText += svgMessage;
        }
        else
        {
            resultText +=
                "SVG dijagram nije generisan jer opcija nije odabrana.\n";
        }

        _resultsTextEdit.setText(resultText);

        td::String status;

        status.format(
            "Status: %s | iteracije: %d | max odstupanje: %.3e",
            result.converged
            ? "konvergirao"
            : "nije konvergirao",
            result.iterations,
            result.maxMismatch);

        _statusLabel.setTitle(status);

        if (_autoOpenCanvasCheckBox.isChecked())
        {
            openNetworkDiagram();
        }
    }

    bool onClick(
        gui::Button* button) override
    {
        if (button == &_runButton)
        {
            runPowerFlow();
            return true;
        }

        if (button == &_resetButton)
        {
            setDefaultConfiguration();
            showStartMessage();

            _statusLabel.setTitle(
                "Status: pocetne vrijednosti su vracene.");

            return true;
        }

        if (button == &_clearButton)
        {
            _resultsTextEdit.clean();

            _statusLabel.setTitle(
                "Status: rezultati su obrisani.");

            return true;
        }

        if (button == &_showNetworkButton)
        {
            openNetworkDiagram();
            return true;
        }

        if (button == &_saveSvgButton)
        {
            if (!_hasSolvedResult)
            {
                _statusLabel.setTitle(
                    "Status: SVG se moze generisati tek nakon proracuna.");

                return true;
            }

            td::String svgMessage;

            const bool saved =
                saveSvg(
                    _lastBuses,
                    _lastBranches,
                    _lastResult,
                    svgMessage);

            _resultsTextEdit.appendString(
                "\nSVG IZLAZ\n");

            _resultsTextEdit.appendString(
                svgMessage);

            _statusLabel.setTitle(
                saved
                ? "Status: SVG dijagram je uspjesno generisan."
                : "Status: generisanje SVG dijagrama nije uspjelo.");

            return true;
        }

        return false;
    }
};