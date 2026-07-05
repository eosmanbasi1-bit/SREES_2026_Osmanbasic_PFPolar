#pragma once

#include <gui/ViewScroller.h>

#include "VoltageProfileView.h"
#include "PowerFlowSolver.h"

class VoltageProfilePanel : public gui::ViewScroller
{
protected:
    VoltageProfileView _profileView;

public:
    VoltageProfilePanel()
        : gui::ViewScroller(
            gui::ViewScroller::Type::ScrollAndAutoHide,
            gui::ViewScroller::Type::ScrollAndAutoHide)
    {
        setContentView(&_profileView);
    }

    void setResult(
        const PowerFlowResult& result)
    {
        _profileView.setResult(result);
    }

    VoltageProfileView& getCanvas()
    {
        return _profileView;
    }
};
