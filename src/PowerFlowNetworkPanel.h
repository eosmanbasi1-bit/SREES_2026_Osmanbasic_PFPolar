#pragma once

#include <gui/ViewScroller.h>

#include "PowerFlowNetworkView.h"
#include "Bus.h"
#include "Branch.h"
#include "PowerFlowSolver.h"

#include <vector>

class PowerFlowNetworkPanel : public gui::ViewScroller
{
protected:
    PowerFlowNetworkView _canvas;

public:
    PowerFlowNetworkPanel()
        : gui::ViewScroller(
            gui::ViewScroller::Type::ScrollAndAutoHide,
            gui::ViewScroller::Type::ScrollAndAutoHide)
    {
        setContentView(&_canvas);
    }

    void setNetworkData(
        const std::vector<Bus>& buses,
        const std::vector<Branch>& branches,
        const PowerFlowResult& result)
    {
        _canvas.setNetworkData(buses, branches, result);
    }

    PowerFlowNetworkView& getCanvas()
    {
        return _canvas;
    }
};