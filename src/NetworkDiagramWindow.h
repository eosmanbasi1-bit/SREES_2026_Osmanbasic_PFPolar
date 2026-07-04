#pragma once

#include <gui/Window.h>

#include "PowerFlowNetworkPanel.h"
#include "Bus.h"
#include "Branch.h"
#include "PowerFlowSolver.h"

#include <vector>

class NetworkDiagramWindow : public gui::Window
{
protected:
    PowerFlowNetworkPanel _networkPanel;

public:
    NetworkDiagramWindow()
        : gui::Window(gui::Geometry(100, 100, 1100, 650))
    {
        setTitle("Prikaz elektroenergetske mreze");
        setCentralView(&_networkPanel);
    }

    void setNetworkData(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowResult& result)
    {
        _networkPanel.setNetworkData(buses, branches, result);
    }

    bool shouldClose() override
    {
        return true;
    }

    void onClose() override
    {
        gui::Window::onClose();
    }
};