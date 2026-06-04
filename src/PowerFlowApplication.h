#pragma once

#include <gui/Application.h>
#include <gui/Window.h>

#include "PowerFlowMainWindow.h"

class PowerFlowApplication : public gui::Application
{
protected:
    gui::Window* createInitialWindow() override
    {
        return new PowerFlowMainWindow();
    }

public:
    PowerFlowApplication(int argc, const char** argv)
        : gui::Application(argc, argv)
    {
    }
};