#pragma once

#include <gui/ViewScroller.h>

#include "ConvergenceGraphView.h"
#include "PowerFlowSolver.h"

class ConvergenceGraphPanel : public gui::ViewScroller
{
protected:
    ConvergenceGraphView _graphView;

public:
    ConvergenceGraphPanel()
        : gui::ViewScroller(
            gui::ViewScroller::Type::ScrollAndAutoHide,
            gui::ViewScroller::Type::ScrollAndAutoHide)
    {
        setContentView(&_graphView);
    }

    void setResult(
        const PowerFlowResult& result)
    {
        _graphView.setResult(result);
    }

    ConvergenceGraphView& getCanvas()
    {
        return _graphView;
    }
};