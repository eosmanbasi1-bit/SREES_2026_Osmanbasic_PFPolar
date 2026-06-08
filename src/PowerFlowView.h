#pragma once

#include "Bus.h"
#include "Branch.h"
#include "DataReader.h"
#include "YBusBuilder.h"
#include "PowerFlowSolver.h"
#include "NetworkDiagramExporter.h"
#include "NetworkDiagramWindow.h"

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
#include <cctype>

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
        : _titleLabel("SREES 2026 - Tokovi snaga u polarnim koordinatama")
        , _descriptionLabel("Na vrhu tekstualnog polja mozes promijeniti ulazne fajlove i opcije prikaza.")
        , _runButton("Pokreni proracun")
        , _resultsLabel("Konfiguracija i rezultati:")
        , _layout(8)
    {
        _layout.append(_titleLabel, td::HAlignment::Center);
        _layout.append(_descriptionLabel, td::HAlignment::Center);

        _layout.appendSpace(10);
        _layout.append(_runButton, td::HAlignment::Center);

        _layout.appendSpace(10);
        _layout.append(_resultsLabel, td::HAlignment::Left);
        _layout.append(_resultsTextEdit);

        setLayout(&_layout);

        showInitialConfiguration();
    }

protected:
    void showInitialConfiguration()
    {
        td::String text;

        text += "KONFIGURACIJA PRORACUNA\n\n";
        text += "Ove vrijednosti mozes promijeniti prije pokretanja proracuna.\n";
        text += "Pazi da ostavis isti format: KLJUC=vrijednost\n\n";

        text += "BUS_FILE=data/bus.txt\n";
        text += "BRANCH_FILE=data/branch.txt\n";
        text += "AUTO_OPEN_CANVAS=DA\n";
        text += "SAVE_SVG=DA\n\n";

        text += "Objasnjenje opcija:\n";
        text += "  BUS_FILE           -> fajl sa podacima o cvorovima\n";
        text += "  BRANCH_FILE        -> fajl sa podacima o granama\n";
        text += "  AUTO_OPEN_CANVAS   -> DA/NE, automatsko otvaranje Canvas prikaza mreze\n";
        text += "  SAVE_SVG           -> DA/NE, spremanje SVG dijagrama mreze\n\n";

        text += "Nakon izmjene konfiguracije klikni 'Pokreni proracun'.\n";

        _resultsTextEdit.setText(text);
    }

    std::string trimText(const std::string& text) const
    {
        int firstIndex = 0;
        int lastIndex = static_cast<int>(text.size()) - 1;

        while (firstIndex <= lastIndex &&
            std::isspace(static_cast<unsigned char>(text[firstIndex])))
        {
            firstIndex++;
        }

        while (lastIndex >= firstIndex &&
            std::isspace(static_cast<unsigned char>(text[lastIndex])))
        {
            lastIndex--;
        }

        if (firstIndex > lastIndex)
        {
            return "";
        }

        return text.substr(
            static_cast<std::size_t>(firstIndex),
            static_cast<std::size_t>(lastIndex - firstIndex + 1));
    }

    std::string toUpperCase(const std::string& text) const
    {
        std::string result = text;

        for (char& character : result)
        {
            character = static_cast<char>(
                std::toupper(static_cast<unsigned char>(character)));
        }

        return result;
    }

    std::string getTextEditContent(gui::TextEdit& textEdit) const
    {
        td::String text = textEdit.getText();
        return text.c_str();
    }

    std::string getConfigValue(
        const std::string& fullText,
        const std::string& key,
        const std::string& defaultValue) const
    {
        const std::string searchKey = key + "=";

        std::size_t position = fullText.find(searchKey);

        if (position == std::string::npos)
        {
            return defaultValue;
        }

        position += searchKey.size();

        std::size_t endPosition = fullText.find('\n', position);

        if (endPosition == std::string::npos)
        {
            endPosition = fullText.size();
        }

        return trimText(fullText.substr(position, endPosition - position));
    }

    bool readYesNoValue(
        const std::string& fullText,
        const std::string& key,
        bool defaultValue) const
    {
        const std::string value =
            toUpperCase(getConfigValue(fullText, key, defaultValue ? "DA" : "NE"));

        if (value == "DA" || value == "YES" || value == "1" || value == "TRUE")
        {
            return true;
        }

        if (value == "NE" || value == "NO" || value == "0" || value == "FALSE")
        {
            return false;
        }

        return defaultValue;
    }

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

    void appendConfigurationBlock(
        td::String& resultText,
        const std::string& busFilePath,
        const std::string& branchFilePath,
        bool autoOpenCanvas,
        bool saveSvg) const
    {
        resultText += "KONFIGURACIJA PRORACUNA\n\n";
        resultText += "Ove vrijednosti mozes promijeniti prije sljedeceg pokretanja proracuna.\n";
        resultText += "Pazi da ostavis isti format: KLJUC=vrijednost\n\n";

        td::String configText;

        configText.format(
            "BUS_FILE=%s\n"
            "BRANCH_FILE=%s\n"
            "AUTO_OPEN_CANVAS=%s\n"
            "SAVE_SVG=%s\n",
            busFilePath.c_str(),
            branchFilePath.c_str(),
            autoOpenCanvas ? "DA" : "NE",
            saveSvg ? "DA" : "NE");

        resultText += configText;
    }

    void appendHeader(
        td::String& resultText,
        const std::string& busFilePath,
        const std::string& branchFilePath,
        bool autoOpenCanvas,
        bool saveSvg) const
    {
        resultText += "SREES 2026 - TOKOVI SNAGA U POLARNIM KOORDINATAMA\n";
        resultText += "Projekat: SREES_2026_Osmanbasic_PFPolar\n";
        resultText += "Metoda: Newton-Raphson\n";
        resultText += "Koordinate: polarne koordinate napona\n";
        resultText += "Nepoznate velicine: uglovi napona i moduli napona, zavisno od tipa cvora\n\n";

        td::String inputInfo;

        inputInfo.format(
            "Koristeni ulazni fajlovi:\n"
            "  Cvorovi: %s\n"
            "  Grane:   %s\n\n"
            "GUI opcije:\n"
            "  Automatsko otvaranje Canvas prikaza: %s\n"
            "  Spremanje SVG dijagrama:             %s\n",
            busFilePath.c_str(),
            branchFilePath.c_str(),
            autoOpenCanvas ? "DA" : "NE",
            saveSvg ? "DA" : "NE");

        resultText += inputInfo;
    }

    void appendMathematicalDescription(td::String& resultText) const
    {
        resultText += "MATEMATICKI MODEL\n\n";

        resultText += "U projektu se rjesava problem tokova snaga u elektroenergetskoj mrezi.\n";
        resultText += "Ulazni podaci su tipovi cvorova, pocetni moduli napona, pocetni uglovi, proizvodnja, potrosnja i impedanse grana.\n\n";

        resultText += "Tipovi cvorova:\n";
        resultText += "  SLACK cvor: poznati su modul i ugao napona. Aktivna i reaktivna snaga se dobijaju kao rezultat.\n";
        resultText += "  PV cvor: poznati su aktivna snaga i modul napona. Ugao napona je nepoznata velicina.\n";
        resultText += "  PQ cvor: poznate su aktivna i reaktivna snaga. Modul i ugao napona su nepoznate velicine.\n\n";

        resultText += "Newton-Raphson metoda iterativno rjesava nelinearni sistem jednacina tokova snaga.\n";
        resultText += "U svakoj iteraciji se formira vektor odstupanja snaga i Jacobian matrica, a zatim se rjesava linearni sistem:\n\n";
        resultText += "  J * dx = mismatch\n\n";

        resultText += "Nakon rjesavanja sistema, korekcije dx se dodaju na trenutne vrijednosti uglova i modula napona.\n";
        resultText += "Postupak se ponavlja dok maksimalno odstupanje ne postane dovoljno malo.\n";
    }

    void appendMatrixImplementation(td::String& resultText) const
    {
        resultText += "IMPLEMENTACIJA MATRICA\n\n";

        resultText += "Numericki dio projekta koristi natID matrice, u skladu sa zahtjevom projekta.\n\n";

        resultText += "Koristene strukture:\n";
        resultText += "  Ybus matrica            -> formira se kao kompleksna admitansna matrica, a dodatno se kreira natID sparse Ybus\n";
        resultText += "  Jacobian matrica J      -> natID dense::DblMatrix\n";
        resultText += "  Vektor odstupanja       -> natID dense::DblMatrix\n";
        resultText += "  Vektor korekcija dx     -> natID dense::DblMatrix\n";
        resultText += "  Linearni sistem         -> rjesava se natID dense solverom\n\n";

        resultText += "Standardni C++ kontejneri se koriste za nematricne podatke, kao sto su liste cvorova, liste grana i rezultati.\n";
    }

    void appendGraphicalImplementation(td::String& resultText) const
    {
        resultText += "GRAFICKI PRIKAZ\n\n";

        resultText += "Za graficki prikaz mreze koristi se natID Canvas.\n";
        resultText += "Canvas nije direktno umetnut u glavni VerticalLayout, jer se takav pristup pokazao nestabilnim u ovoj konfiguraciji GUI-ja.\n";
        resultText += "Umjesto toga, Canvas je postavljen unutar gui::ViewScroller objekta, a ViewScroller je centralni view posebnog prozora NetworkDiagramWindow.\n";
        resultText += "Ovaj pristup prati princip iz natID primjera TestScrolledCanvas.\n\n";

        resultText += "U Canvas prozoru:\n";
        resultText += "  cvorovi se crtaju kao kruznice,\n";
        resultText += "  grane se crtaju kao linije izmedu cvorova,\n";
        resultText += "  oznake cvorova, tipovi cvorova i izracunati naponi se ispisuju tekstualno.\n\n";

        resultText += "Pored Canvas prikaza, program moze generisati i SVG dijagram mreze za dokumentaciju i prezentaciju.\n";
    }

    void appendNetworkTopology(
        td::String& resultText,
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches) const
    {
        resultText += "TOPOLOGIJA MREZE\n\n";

        resultText += "Cvorovi:\n";

        for (const auto& bus : buses)
        {
            td::String line;
            line.format(
                "  Cvor %d [%s]\n",
                bus.id,
                busTypeToString(bus.type));

            resultText += line;
        }

        resultText += "\nGrane:\n";

        for (const auto& branch : branches)
        {
            td::String line;
            line.format(
                "  Cvor %d  <---->  Cvor %d     R = %.6f, X = %.6f, B = %.6f\n",
                branch.from,
                branch.to,
                branch.r,
                branch.x,
                branch.b);

            resultText += line;
        }

        resultText += "\nLista povezanosti:\n";

        for (const auto& bus : buses)
        {
            td::String line;
            line.format("  Cvor %d je povezan sa: ", bus.id);
            resultText += line;

            bool hasConnection = false;

            for (const auto& branch : branches)
            {
                if (branch.from == bus.id)
                {
                    td::String neighborText;
                    neighborText.format("Cvor %d  ", branch.to);
                    resultText += neighborText;
                    hasConnection = true;
                }
                else if (branch.to == bus.id)
                {
                    td::String neighborText;
                    neighborText.format("Cvor %d  ", branch.from);
                    resultText += neighborText;
                    hasConnection = true;
                }
            }

            if (!hasConnection)
            {
                resultText += "nema veza";
            }

            resultText += "\n";
        }

        resultText += "\nTopologija se formira automatski iz fajla sa podacima o granama.\n";
    }

    void appendInputBuses(
        td::String& resultText,
        const std::vector<Bus>& buses) const
    {
        resultText += "ULAZNI PODACI O CVOROVIMA\n\n";

        resultText += "Cvor  Tip      V [pu]       Ugao [rad]       Pg          Qg          Pl          Ql\n";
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
        resultText += "ULAZNI PODACI O GRANAMA\n\n";

        resultText += "Od     Do     R             X             B\n";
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
        resultText += "YBUS MATRICA\n\n";

        resultText += "Ispod je prikazana admitansna matrica mreze koja se koristi u proracunu.\n";
        resultText += "U projektu se dodatno kreira i natID sparse kompleksna Ybus matrica.\n\n";

        for (int i = 0; i < static_cast<int>(yBus.size()); ++i)
        {
            td::String rowText;
            rowText.format("Red %d:\n", i + 1);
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

    void appendPowerFlowSummary(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        td::String summaryText;

        summaryText.format(
            "REZULTAT NEWTON-RAPHSON PRORACUNA\n\n"
            "Konvergencija ostvarena: %s\n"
            "Broj iteracija:          %d\n"
            "Maksimalno odstupanje:   %.12g\n",
            result.converged ? "DA" : "NE",
            result.iterations,
            result.maxMismatch);

        resultText += summaryText;
    }

    void appendFinalVoltages(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        resultText += "KONACNI NAPONI U CVOROVIMA\n\n";

        resultText += "Cvor  V [pu]        Ugao [stepeni]\n";
        resultText += "----------------------------------\n";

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

    void appendBusPowers(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        resultText += "IZRACUNATE SNAGE PO CVOROVIMA\n\n";

        resultText += "Cvor  Tip      Pcalc        Qcalc        Pnet         Qnet         dP           dQ\n";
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

        resultText += "\nTumacenje:\n";
        resultText += "  Pcalc, Qcalc -> izracunata aktivna i reaktivna injektirana snaga u cvoru\n";
        resultText += "  Pnet, Qnet   -> zadana neto snaga, odnosno proizvodnja umanjena za potrosnju\n";
        resultText += "  dP, dQ       -> odstupanja snaga nakon zavrsetka iterativnog postupka\n";

        resultText += "\nNapomena:\n";
        resultText += "  Kod SLACK cvora P i Q nisu zadane jednacine, pa se njegova odstupanja ne koriste za konvergenciju.\n";
        resultText += "  Kod PV cvora reaktivna snaga Q nije zadana jednacina, pa se dQ tog cvora ne koristi za konvergenciju.\n";
    }

    void appendBranchFlows(
        td::String& resultText,
        const PowerFlowResult& result) const
    {
        resultText += "TOKOVI SNAGA PO GRANAMA\n\n";

        resultText += "Grana       Pij          Qij          Pji          Qji          Pgub        Qgub\n";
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
            "SAZETAK\n\n"
            "Broj sacuvanih rezultata po cvorovima: %d\n"
            "Broj sacuvanih rezultata po granama:   %d\n",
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
                "Fajl sa rezultatima: %s\n",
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
                "Fajl sa rezultatima: %s\n"
                "Napomena: izvorni res folder nije bio dostupan, pa je fajl sacuvan u runtime res folder.\n",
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
                "Fajl sa rezultatima: %s\n"
                "Napomena: res folderi nisu bili dostupni, pa je fajl sacuvan pored izvrsne datoteke.\n",
                fallbackPath);

            return true;
        }

        saveMessage = "Fajl sa rezultatima: spremanje nije uspjelo.\n";
        return false;
    }

    bool saveNetworkDiagramToFile(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowResult& result,
        td::String& saveMessage) const
    {
        std::string exporterMessage;

        const std::string sourceDiagramPath =
            std::string(PROJECT_SOURCE_DIR) + "/res/network_diagram.svg";

        if (NetworkDiagramExporter::exportToSvg(
            buses,
            branches,
            result,
            sourceDiagramPath,
            exporterMessage))
        {
            saveMessage.format("%s\n", exporterMessage.c_str());
            return true;
        }

        const std::string runtimeDiagramPath = "res/network_diagram.svg";

        if (NetworkDiagramExporter::exportToSvg(
            buses,
            branches,
            result,
            runtimeDiagramPath,
            exporterMessage))
        {
            saveMessage.format(
                "%s\n"
                "Napomena: izvorni res folder nije bio dostupan, pa je SVG sacuvan u runtime res folder.\n",
                exporterMessage.c_str());

            return true;
        }

        const std::string fallbackDiagramPath = "network_diagram.svg";

        if (NetworkDiagramExporter::exportToSvg(
            buses,
            branches,
            result,
            fallbackDiagramPath,
            exporterMessage))
        {
            saveMessage.format(
                "%s\n"
                "Napomena: res folderi nisu bili dostupni, pa je SVG sacuvan pored izvrsne datoteke.\n",
                exporterMessage.c_str());

            return true;
        }

        saveMessage = "SVG dijagram mreze: spremanje nije uspjelo.\n";
        return false;
    }

    void showValidationError(
        const std::string& validationMessage)
    {
        td::String resultText;

        resultText += "KONFIGURACIJA PRORACUNA\n\n";
        resultText += "BUS_FILE=data/bus.txt\n";
        resultText += "BRANCH_FILE=data/branch.txt\n";
        resultText += "AUTO_OPEN_CANVAS=DA\n";
        resultText += "SAVE_SVG=DA\n";

        appendSeparator(resultText);

        resultText += "GRESKA U ULAZNIM PODACIMA\n\n";

        td::String errorLine;
        errorLine.format(
            "Poruka validacije: %s\n",
            validationMessage.c_str());

        resultText += errorLine;

        resultText += "\nProracun nije pokrenut jer ulazni podaci nisu ispravni.\n";
        resultText += "Provjeri fajlove sa podacima o cvorovima i granama, pa ponovo pokreni proracun.\n";

        _resultsTextEdit.setText(resultText);
    }

    void openNetworkDiagramWindow(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowResult& result)
    {
        NetworkDiagramWindow* networkDiagramWindow = new NetworkDiagramWindow();

        networkDiagramWindow->setNetworkData(
            buses,
            branches,
            result);

        networkDiagramWindow->open();
        networkDiagramWindow->setFocus();
    }

    bool onClick(gui::Button* pBtn) override
    {
        if (pBtn == &_runButton)
        {
            const std::string configurationText =
                getTextEditContent(_resultsTextEdit);

            const std::string busFilePath =
                getConfigValue(configurationText, "BUS_FILE", "data/bus.txt");

            const std::string branchFilePath =
                getConfigValue(configurationText, "BRANCH_FILE", "data/branch.txt");

            const bool autoOpenCanvas =
                readYesNoValue(configurationText, "AUTO_OPEN_CANVAS", true);

            const bool saveSvg =
                readYesNoValue(configurationText, "SAVE_SVG", true);

            const auto buses = DataReader::readBuses(busFilePath);
            const auto branches = DataReader::readBranches(branchFilePath);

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

            appendConfigurationBlock(
                resultText,
                busFilePath,
                branchFilePath,
                autoOpenCanvas,
                saveSvg);

            appendSeparator(resultText);
            appendHeader(
                resultText,
                busFilePath,
                branchFilePath,
                autoOpenCanvas,
                saveSvg);

            appendSeparator(resultText);
            appendMathematicalDescription(resultText);

            appendSeparator(resultText);
            appendMatrixImplementation(resultText);

            appendSeparator(resultText);
            appendGraphicalImplementation(resultText);

            appendSeparator(resultText);
            appendNetworkTopology(resultText, buses, branches);

            appendSeparator(resultText);
            appendInputBuses(resultText, buses);

            appendSeparator(resultText);
            appendInputBranches(resultText, branches);

            appendSeparator(resultText);
            appendYBusMatrix(resultText, yBus);

            appendSeparator(resultText);
            appendPowerFlowSummary(resultText, result);

            appendSeparator(resultText);
            appendFinalVoltages(resultText, result);

            appendSeparator(resultText);
            appendBusPowers(resultText, result);

            appendSeparator(resultText);
            appendBranchFlows(resultText, result);

            appendSeparator(resultText);
            appendSummary(resultText, result);

            appendSeparator(resultText);

            td::String resultFileMessage;
            saveResultsToFile(resultText, resultFileMessage);

            resultText += "IZLAZNI FAJLOVI\n\n";
            resultText += resultFileMessage;

            if (saveSvg)
            {
                td::String diagramFileMessage;
                saveNetworkDiagramToFile(buses, branches, result, diagramFileMessage);
                resultText += diagramFileMessage;
            }
            else
            {
                resultText += "SVG dijagram mreze nije sacuvan jer je opcija SAVE_SVG postavljena na NE.\n";
            }

            resultText += "\nCANVAS PRIKAZ\n\n";

            if (autoOpenCanvas)
            {
                resultText += "Canvas prozor se automatski otvara nakon zavrsetka proracuna.\n";
            }
            else
            {
                resultText += "Canvas prozor nije automatski otvoren jer je opcija AUTO_OPEN_CANVAS postavljena na NE.\n";
            }

            _resultsTextEdit.setText(resultText);

            if (autoOpenCanvas)
            {
                openNetworkDiagramWindow(buses, branches, result);
            }

            return true;
        }

        return false;
    }
};