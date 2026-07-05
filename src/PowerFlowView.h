#pragma once

#include "Bus.h"
#include "Branch.h"
#include "DataReader.h"
#include "YBusBuilder.h"
#include "PowerFlowSolver.h"
#include "PowerFlowSettings.h"
#include "NetworkDiagramExporter.h"
#include "NetworkDiagramWindow.h"
#include "ConvergenceGraphWindow.h"
#include "VoltageProfileWindow.h"

#include <gui/StandardTabView.h>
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
#include <functional>
#include <string>
#include <vector>

#ifndef PROJECT_SOURCE_DIR
#define PROJECT_SOURCE_DIR "."
#endif


class PowerFlowTextPage : public gui::View
{
protected:
    gui::TextEdit _textEdit;
    gui::GridLayout _gridLayout;

public:
    PowerFlowTextPage()
        : _gridLayout(1, 1)
    {
        gui::GridComposer gridComposer(_gridLayout);

        gridComposer.appendRow(_textEdit, 0);

        setLayout(&_gridLayout);
    }

    void setText(
        const td::String& text)
    {
        _textEdit.setText(text);
    }

    void clean()
    {
        _textEdit.clean();
    }

    gui::TextEdit& getTextEdit()
    {
        return _textEdit;
    }
};


class PowerFlowCalculationPage : public gui::View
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
    gui::Button _showConvergenceButton;
    gui::Button _showVoltageProfileButton;
    gui::Button _saveSvgButton;
    gui::Button _runButton;

    gui::HorizontalLayout _buttonLayout;

    gui::Label _statusLabel;
    gui::TextEdit _informationTextEdit;

    gui::GridLayout _gridLayout;

    std::function<void()> _onRun;
    std::function<void()> _onReset;
    std::function<void()> _onClear;
    std::function<void()> _onShowNetwork;
    std::function<void()> _onShowConvergence;
    std::function<void()> _onShowVoltageProfile;
    std::function<void()> _onSaveSvg;

public:
    PowerFlowCalculationPage()
        : _titleLabel("Tokovi snaga u polarnim koordinatama")
        , _descriptionLabel("Newton-Raphson metoda | natID dense i sparse matrice")
        , _busFileLabel("Datoteka cvorova:")
        , _branchFileLabel("Datoteka grana:")
        , _toleranceLabel("Tolerancija epsilon:")
        , _maxIterationsLabel("Maksimalan broj iteracija:")
        , _autoOpenCanvasCheckBox("Automatski otvori prikaz mreze")
        , _saveSvgCheckBox("Sacuvaj SVG dijagram mreze")
        , _resetButton("Vrati pocetne")
        , _clearButton("Ocisti rezultate")
        , _showNetworkButton("Otvori mrezu")
        , _showConvergenceButton("Graf konvergencije")
        , _showVoltageProfileButton("Profil napona")
        , _saveSvgButton("Generisi SVG")
        , _runButton("Pokreni proracun")
        , _buttonLayout(8)
        , _statusLabel("Status: aplikacija je spremna za pokretanje proracuna.")
        , _gridLayout(9, 4)
    {
        _busFileEdit.setToolTip(
            "Relativna ili apsolutna putanja do fajla sa podacima o cvorovima.");

        _branchFileEdit.setToolTip(
            "Relativna ili apsolutna putanja do fajla sa podacima o granama.");

        _toleranceEdit.setToolTip(
            "Newton-Raphson staje kada maksimalno odstupanje postane manje od epsilon.");

        _maxIterationsEdit.setToolTip(
            "Najveci dozvoljeni broj Newton-Raphson iteracija.");

        _resetButton.setType(gui::Button::Type::Default);
        _clearButton.setType(gui::Button::Type::Destructive);
        _showNetworkButton.setType(gui::Button::Type::Constructive);
        _showConvergenceButton.setType(gui::Button::Type::Constructive);
        _showVoltageProfileButton.setType(gui::Button::Type::Constructive);
        _saveSvgButton.setType(gui::Button::Type::Constructive);

        _runButton.setAsDefault();
        _runButton.setType(gui::Button::Type::Constructive);

        _buttonLayout
            << _resetButton
            << _clearButton;

        _buttonLayout.appendSpacer();

        _buttonLayout
            << _showNetworkButton
            << _showConvergenceButton
            << _showVoltageProfileButton
            << _saveSvgButton
            << _runButton;

        gui::GridComposer gridComposer(_gridLayout);

        gridComposer.appendRow(_titleLabel, 0);
        gridComposer.appendRow(_descriptionLabel, 0);

        gridComposer.appendRow(_busFileLabel)
            << _busFileEdit
            << _branchFileLabel
            << _branchFileEdit;

        gridComposer.appendRow(_toleranceLabel)
            << _toleranceEdit
            << _maxIterationsLabel
            << _maxIterationsEdit;

        gridComposer.appendRow(_autoOpenCanvasCheckBox, 0);
        gridComposer.appendRow(_saveSvgCheckBox, 0);
        gridComposer.appendRow(_buttonLayout, 0);
        gridComposer.appendRow(_statusLabel, 0);
        gridComposer.appendRow(_informationTextEdit, 0);

        setLayout(&_gridLayout);

        setDefaultConfiguration();
        setStartInformation();
    }

    void setHandlers(
        std::function<void()> onRun,
        std::function<void()> onReset,
        std::function<void()> onClear,
        std::function<void()> onShowNetwork,
        std::function<void()> onShowConvergence,
        std::function<void()> onShowVoltageProfile,
        std::function<void()> onSaveSvg)
    {
        _onRun = onRun;
        _onReset = onReset;
        _onClear = onClear;
        _onShowNetwork = onShowNetwork;
        _onShowConvergence = onShowConvergence;
        _onShowVoltageProfile = onShowVoltageProfile;
        _onSaveSvg = onSaveSvg;
    }

    void setDefaultConfiguration()
    {
        _busFileEdit.setText("data/bus.txt");
        _branchFileEdit.setText("data/branch.txt");

        _toleranceEdit.setText("0.000001");
        _maxIterationsEdit.setText("20");

        _autoOpenCanvasCheckBox.setChecked(true, false);
        _saveSvgCheckBox.setChecked(true, false);
    }

    void setStartInformation()
    {
        td::String text;

        text += "KORACI ZA PRORACUN\n\n";
        text += "1. Provjerite putanje do fajlova sa cvorovima i granama.\n";
        text += "2. Postavite toleranciju epsilon i maksimalan broj iteracija.\n";
        text += "3. Kliknite 'Pokreni proracun'.\n\n";

        text += "Nakon uspjesnog proracuna:\n";
        text += "  - Rezultati: sazet pregled napona, tokova i konvergencije.\n";
        text += "  - Detalji: ulazni podaci, snage po cvorovima i Ybus.\n";
        text += "  - Pomoc: kratko objasnjenje tipova cvorova i parametara.\n";

        _informationTextEdit.setText(text);
    }

    void setStatus(
        const char* text)
    {
        _statusLabel.setTitle(text);
    }

    void setStatus(
        const td::String& text)
    {
        _statusLabel.setTitle(text);
    }

    std::string getBusFilePath() const
    {
        return getTrimmedText(_busFileEdit);
    }

    std::string getBranchFilePath() const
    {
        return getTrimmedText(_branchFileEdit);
    }

    std::string getToleranceText() const
    {
        return getTrimmedText(_toleranceEdit);
    }

    std::string getMaxIterationsText() const
    {
        return getTrimmedText(_maxIterationsEdit);
    }

    bool shouldAutoOpenNetwork() const
    {
        return _autoOpenCanvasCheckBox.isChecked();
    }

    bool shouldSaveSvg() const
    {
        return _saveSvgCheckBox.isChecked();
    }

protected:
    std::string getTrimmedText(
        const gui::LineEdit& lineEdit) const
    {
        const td::String text =
            lineEdit.getText();

        const std::string stdText =
            text.c_str();

        const std::size_t first =
            stdText.find_first_not_of(" \t\r\n");

        if (first == std::string::npos)
        {
            return "";
        }

        const std::size_t last =
            stdText.find_last_not_of(" \t\r\n");

        return stdText.substr(
            first,
            last - first + 1);
    }

    bool onClick(
        gui::Button* button) override
    {
        if (button == &_runButton)
        {
            if (_onRun)
            {
                _onRun();
            }

            return true;
        }

        if (button == &_resetButton)
        {
            setDefaultConfiguration();
            setStartInformation();

            if (_onReset)
            {
                _onReset();
            }

            return true;
        }

        if (button == &_clearButton)
        {
            if (_onClear)
            {
                _onClear();
            }

            return true;
        }

        if (button == &_showNetworkButton)
        {
            if (_onShowNetwork)
            {
                _onShowNetwork();
            }

            return true;
        }

        if (button == &_showConvergenceButton)
        {
            if (_onShowConvergence)
            {
                _onShowConvergence();
            }

            return true;
        }

        if (button == &_showVoltageProfileButton)
        {
            if (_onShowVoltageProfile)
            {
                _onShowVoltageProfile();
            }

            return true;
        }

        if (button == &_saveSvgButton)
        {
            if (_onSaveSvg)
            {
                _onSaveSvg();
            }

            return true;
        }

        return false;
    }
};


class PowerFlowView : public gui::StandardTabView
{
protected:
    PowerFlowCalculationPage _calculationPage;
    PowerFlowTextPage _resultsPage;
    PowerFlowTextPage _detailsPage;
    PowerFlowTextPage _helpPage;

    std::vector<Bus> _lastBuses;
    std::vector<Branch> _lastBranches;
    PowerFlowResult _lastResult;

    bool _hasSolvedResult = false;

public:
    PowerFlowView()
    {
        addView(&_calculationPage, "Proracun");
        addView(&_resultsPage, "Rezultati");
        addView(&_detailsPage, "Detalji");
        addView(&_helpPage, "Pomoc");

        _calculationPage.setHandlers(
            [this]()
            {
                runPowerFlow();
            },
            [this]()
            {
                resetApplication();
            },
            [this]()
            {
                clearResults();
            },
            [this]()
            {
                openNetworkDiagram();
            },
            [this]()
            {
                openConvergenceGraph();
            },
            [this]()
            {
                openVoltageProfile();
            },
            [this]()
            {
                generateSvg();
            });

        setHelpText();
        setStartResultText();
        setStartDetailsText();
    }

protected:
    void setHelpText()
    {
        td::String text;

        text += "POMOC\n\n";

        text += "1. Tipovi cvorova\n\n";
        text += "SLACK cvor\n";
        text += "  Referentni cvor. Poznati su modul i ugao napona.\n\n";

        text += "PV cvor\n";
        text += "  Poznati su aktivna snaga P i modul napona V.\n";
        text += "  U Newton-Raphson postupku odredjuje se ugao napona.\n\n";

        text += "PQ cvor\n";
        text += "  Poznate su aktivna i reaktivna snaga, P i Q.\n";
        text += "  Odredjuju se modul i ugao napona.\n\n";

        text += "2. Epsilon\n\n";
        text += "Epsilon je kriterij zaustavljanja Newton-Raphson postupka.\n";
        text += "Proracun konvergira kada maksimalno odstupanje postane manje od epsilon.\n";
        text += "Manja vrijednost epsilon daje strozi kriterij i obicno vise iteracija.\n\n";

        text += "3. Graf konvergencije\n\n";
        text += "Graf prikazuje maksimalno odstupanje nakon svake iteracije.\n";
        text += "Vertikalna osa je logaritamska, jer se odstupanje moze smanjiti za vise redova velicine.\n\n";

        text += "4. Profil napona\n\n";
        text += "Profil napona prikazuje module napona V [pu] po cvorovima.\n";
        text += "Isprekidana referentna linija oznacava V = 1.0 pu.\n\n";

        text += "5. Koordinate\n\n";
        text += "Proracun koristi polarni oblik napona: V_i * exp(j * delta_i).\n";
        text += "Nepoznate su uglovi PV i PQ cvorova te moduli PQ cvorova.\n\n";

        text += "6. Qmin i Qmax granice PV generatora\n\n";
        text += "PV cvor odrzava zadani modul napona samo dok je potrebna reaktivna snaga unutar granica Qmin i Qmax.\n";
        text += "Kada je granica dostignuta, Qg se postavlja na Qmin ili Qmax, a cvor prelazi iz PV u PQ.\n";

        _helpPage.setText(text);
    }

    void setStartResultText()
    {
        td::String text;

        text += "REZULTATI PRORACUNA\n\n";
        text += "Nakon pokretanja proracuna ovdje ce biti prikazani:\n\n";
        text += "  - status konvergencije,\n";
        text += "  - broj iteracija,\n";
        text += "  - tok konvergencije,\n";
        text += "  - konacni naponi,\n";
        text += "  - tokovi snaga po granama.\n";

        _resultsPage.setText(text);
    }

    void setStartDetailsText()
    {
        td::String text;

        text += "DETALJI PRORACUNA\n\n";
        text += "Nakon pokretanja proracuna ovdje ce biti prikazani:\n\n";
        text += "  - ulazni podaci o cvorovima i granama,\n";
        text += "  - izracunate snage po cvorovima,\n";
        text += "  - admitansna matrica Ybus = G + jB,\n";
        text += "  - putanje izlaznih fajlova.\n";

        _detailsPage.setText(text);
    }

    void resetApplication()
    {
        setStartResultText();
        setStartDetailsText();

        _hasSolvedResult = false;

        _calculationPage.setStatus(
            "Status: pocetne vrijednosti su vracene.");
    }

    void clearResults()
    {
        _resultsPage.clean();
        _detailsPage.clean();

        _calculationPage.setStatus(
            "Status: rezultati su obrisani.");
    }

    bool parsePositiveDouble(
        const std::string& text,
        double& value) const
    {
        try
        {
            std::size_t consumedCharacters = 0;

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
            std::size_t consumedCharacters = 0;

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
            _calculationPage.getBusFilePath();

        branchFilePath =
            _calculationPage.getBranchFilePath();

        const std::string toleranceText =
            _calculationPage.getToleranceText();

        const std::string maxIterationsText =
            _calculationPage.getMaxIterationsText();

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

    void appendConvergenceHistory(
        td::String& text,
        const PowerFlowResult& result) const
    {
        text += "TOK KONVERGENCIJE\n\n";
        text += "Iteracija    Maksimalno odstupanje\n";
        text += "----------------------------------\n";

        for (int i = 0;
            i < static_cast<int>(result.mismatchHistory.size());
            ++i)
        {
            td::String line;

            line.format(
                "%-12d %.12e\n",
                i + 1,
                result.mismatchHistory[i]);

            text += line;
        }
    }

    void appendReactivePowerLimitEvents(
        td::String& text,
        const PowerFlowResult& result) const
    {
        text += "Q GRANICE GENERATORA\n\n";

        if (result.reactivePowerLimitEvents.empty())
        {
            text += "Nijedan PV cvor nije dostigao Qmin ili Qmax granicu.\n";
            return;
        }

        text += "Cvor  Granica   Trazena Qg    Primijenjena Qg\n";
        text += "------------------------------------------------\n";

        for (const auto& event :
            result.reactivePowerLimitEvents)
        {
            td::String line;

            line.format(
                "%-5d %-9s %-13.6f %-13.6f\n",
                event.busId,
                event.upperLimitReached
                ? "Qmax"
                : "Qmin",
                event.requiredQg,
                event.appliedQg);

            text += line;
        }

        text += "\nNapomena: cvor koji dostigne Q granicu prelazi iz PV u PQ.\n";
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
                "  Cvor %d [%s]: V=%.6f, ugao=%.6f rad, Pg=%.6f, Qg=%.6f, Pl=%.6f, Ql=%.6f, Gsh=%.6f, Bsh=%.6f\n",
                bus.id,
                busTypeToString(bus.type),
                bus.voltage,
                bus.angle,
                bus.pg,
                bus.qg,
                bus.pl,
                bus.ql,
                bus.gSh,
                bus.bSh);

            text += line;

            if (bus.hasReactivePowerLimits)
            {
                td::String limitLine;

                limitLine.format(
                    "    Qmin=%.6f, Qmax=%.6f\n",
                    bus.qMin,
                    bus.qMax);

                text += limitLine;
            }
        }

        text += "\nGrane:\n";

        for (const auto& branch : branches)
        {
            td::String line;

            line.format(
                "  Grana %d-%d: R=%.6f, X=%.6f, B=%.6f, tap=%.6f, fazni pomak=%.6f deg\n",
                branch.from,
                branch.to,
                branch.r,
                branch.x,
                branch.b,
                branch.tapMagnitude,
                branch.phaseShiftDegrees);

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

    void showError(
        const std::string& errorMessage)
    {
        td::String resultText;

        resultText += "GRESKA PRI POKRETANJU PRORACUNA\n\n";

        td::String message;

        message.format(
            "%s\n",
            errorMessage.c_str());

        resultText += message;
        resultText += "\nProvjerite ulazne vrijednosti i pokusajte ponovo.\n";

        _resultsPage.setText(resultText);

        _calculationPage.setStatus(
            "Status: greska pri pokretanju proracuna.");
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

        _lastBuses =
            result.finalBuses.empty()
            ? buses
            : result.finalBuses;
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

        appendConvergenceHistory(
            resultText,
            result);

        appendSeparator(resultText);

        appendReactivePowerLimitEvents(
            resultText,
            result);

        appendSeparator(resultText);

        appendFinalVoltages(
            resultText,
            result);

        appendSeparator(resultText);

        appendBranchFlows(
            resultText,
            result);

        td::String detailsText;

        detailsText += "DETALJI PRORACUNA\n";

        appendSeparator(detailsText);

        appendInputData(
            detailsText,
            buses,
            branches);

        appendSeparator(detailsText);

        appendBusPowers(
            detailsText,
            result);

        appendSeparator(detailsText);

        appendYBus(
            detailsText,
            yBusData);

        td::String fullReport;

        fullReport += resultText;

        appendSeparator(fullReport);

        fullReport += detailsText;

        td::String resultsFileMessage;

        saveResultsToFile(
            fullReport,
            resultsFileMessage);

        detailsText += "\n";

        appendSeparator(detailsText);

        detailsText += "IZLAZNI FAJLOVI\n\n";
        detailsText += resultsFileMessage;

        if (_calculationPage.shouldSaveSvg())
        {
            td::String svgMessage;

            saveSvg(
                buses,
                branches,
                result,
                svgMessage);

            detailsText += svgMessage;
        }
        else
        {
            detailsText +=
                "SVG dijagram nije generisan jer opcija nije odabrana.\n";
        }

        _resultsPage.setText(resultText);
        _detailsPage.setText(detailsText);

        td::String status;

        status.format(
            "Status: %s | iteracije: %d | max odstupanje: %.3e",
            result.converged
            ? "konvergirao"
            : "nije konvergirao",
            result.iterations,
            result.maxMismatch);

        _calculationPage.setStatus(status);

        if (_calculationPage.shouldAutoOpenNetwork())
        {
            openNetworkDiagram();
        }
    }

    void openNetworkDiagram()
    {
        if (!_hasSolvedResult)
        {
            _calculationPage.setStatus(
                "Status: prvo pokrenite proracun, zatim otvorite prikaz mreze.");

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

    void openConvergenceGraph()
    {
        if (!_hasSolvedResult)
        {
            _calculationPage.setStatus(
                "Status: prvo pokrenite proracun, zatim otvorite graf konvergencije.");

            return;
        }

        if (_lastResult.mismatchHistory.empty())
        {
            _calculationPage.setStatus(
                "Status: podaci o konvergenciji nisu dostupni.");

            return;
        }

        ConvergenceGraphWindow* convergenceGraphWindow =
            new ConvergenceGraphWindow();

        convergenceGraphWindow->setResult(
            _lastResult);

        convergenceGraphWindow->open();
        convergenceGraphWindow->setFocus();
    }

    void openVoltageProfile()
    {
        if (!_hasSolvedResult)
        {
            _calculationPage.setStatus(
                "Status: prvo pokrenite proracun, zatim otvorite profil napona.");

            return;
        }

        if (_lastResult.voltages.empty())
        {
            _calculationPage.setStatus(
                "Status: podaci o naponima nisu dostupni.");

            return;
        }

        VoltageProfileWindow* voltageProfileWindow =
            new VoltageProfileWindow();

        voltageProfileWindow->setResult(
            _lastResult);

        voltageProfileWindow->open();
        voltageProfileWindow->setFocus();
    }

    void generateSvg()
    {
        if (!_hasSolvedResult)
        {
            _calculationPage.setStatus(
                "Status: SVG se moze generisati tek nakon proracuna.");

            return;
        }

        td::String svgMessage;

        const bool saved =
            saveSvg(
                _lastBuses,
                _lastBranches,
                _lastResult,
                svgMessage);

        td::String detailsText;

        detailsText += "\nSVG IZLAZ\n";
        detailsText += svgMessage;

        _detailsPage.getTextEdit().appendString(
            detailsText);

        _calculationPage.setStatus(
            saved
            ? "Status: SVG dijagram je uspjesno generisan."
            : "Status: generisanje SVG dijagrama nije uspjelo.");
    }
};