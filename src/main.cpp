#include "PowerFlowApplication.h"

#include <td/StringConverter.h>
#include <gui/WinMain.h>

int main(int argc, const char* argv[])
{
    PowerFlowApplication app(argc, argv);
    app.init("EN");
    return app.run();
}