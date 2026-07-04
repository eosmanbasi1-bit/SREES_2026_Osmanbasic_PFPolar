#pragma once

#include <gui/Window.h>

#include "PowerFlowView.h"

class PowerFlowMainWindow : public gui::Window
{
protected:
    PowerFlowView _powerFlowView;

public:
    PowerFlowMainWindow()
        : gui::Window(gui::Geometry(50, 50, 1280, 820))
    {
        setTitle("Tokovi snaga - polarne koordinate");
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