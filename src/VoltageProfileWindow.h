#pragma once

#include "VoltageProfilePanel.h"
#include "PowerFlowSolver.h"

#include <gui/Window.h>

class VoltageProfileWindow : public gui::Window
{
protected:
    VoltageProfilePanel _profilePanel;

public:
    VoltageProfileWindow()
        : gui::Window(gui::Geometry(150, 150, 1100, 650))
    {
        setTitle("Voltage profile");
        setCentralView(&_profilePanel);
    }

    void setResult(
        const PowerFlowResult& result)
    {
        _profilePanel.setResult(result);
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
