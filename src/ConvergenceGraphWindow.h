#pragma once

#include "ConvergenceGraphPanel.h"
#include "PowerFlowSolver.h"

#include <gui/Window.h>

class ConvergenceGraphWindow : public gui::Window
{
protected:
    ConvergenceGraphPanel _graphPanel;

public:
    ConvergenceGraphWindow()
        : gui::Window(gui::Geometry(120, 120, 1100, 650))
    {
        setTitle("Graf konvergencije");
        setCentralView(&_graphPanel);
    }

    void setResult(
        const PowerFlowResult& result)
    {
        _graphPanel.setResult(result);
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