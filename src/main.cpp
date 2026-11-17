/************************************************************************
 *
 *  xmdv - MD File Viewer for Linux, GTKMM 4 port of WinMDV
 *
 *  FILE:      main.cpp
 *
 *  PURPOSE:   Process entry point. Applies the environment workarounds a
 *             WSLg session needs before GTK initialises, then hands control
 *             to XmdvApp.
 *
 *  Update:    2026.11 Created for xmdv, port of WinMDV
 *
 ************************************************************************/

#include "XmdvApp.h"

#include <cerrno>
#include <cstdlib>
#include <exception>
#include <iostream>

namespace {

/************************************************************************
 *  setDefault
 *
 *  Sets an environment variable only when the user has not chosen a
 *  value, so explicit settings always win.
 ************************************************************************/
void setDefault(const char* name, const char* value, const char* purpose)
{
    if (std::getenv(name) != nullptr) {
        return;
    }
    const int result = ::setenv(name, value, 0);
    if (result != 0) {
        std::cerr << "xmdv: warning: unable to " << purpose << " (errno " << errno << ").\n";
    }
}

/************************************************************************
 *  configureWslGraphics
 *
 *  WSLg's Wayland and GL paths are unreliable for GTK 4; X11 with the
 *  Cairo renderer draws correctly everywhere, at no cost for a reader.
 ************************************************************************/
void configureWslGraphics()
{
    const bool runningUnderWsl = std::getenv("WSL_DISTRO_NAME") != nullptr ||
                                 std::getenv("WSL_INTEROP") != nullptr;
    if (!runningUnderWsl) {
        return;
    }
    setDefault("GDK_BACKEND", "x11", "select the WSL-safe X11 backend");
    setDefault("GSK_RENDERER", "cairo", "select the WSL-safe Cairo renderer");
    setDefault("LIBGL_ALWAYS_SOFTWARE", "1", "disable WSL hardware GL probing");
}

} // namespace

int main(int argc, char** argv)
{
    configureWslGraphics();
    try {
        xmdv::XmdvApp app;
        return app.run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "xmdv: " << error.what() << '\n';
        return 1;
    }
}
