#pragma once

#include <gui/Window.h>

#include "PowerFlowView.h"

class PowerFlowMainWindow : public gui::Window
{
protected:
    PowerFlowView _powerFlowView;

public:
    PowerFlowMainWindow()
        : gui::Window(gui::Geometry(50, 50, 900, 600))
    {
        setCentralView(&_powerFlowView);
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