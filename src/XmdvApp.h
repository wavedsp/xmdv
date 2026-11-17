/************************************************************************
 *
 *  xmdv - Main Application Header
 *
 *  FILE:      XmdvApp.h
 *
 *  PURPOSE:   The application class that owns the main window: tabs,
 *             toolbar, contents sidebar, find bar and status line around
 *             the read-only reader. Counterpart of the App class in WinMDV
 *             src/main.cpp.
 *
 *             Everything is hidden behind a pimpl so that the GTKMM headers
 *             stay out of the rest of the program.
 *
 *  Update:    2026.11 Created for xmdv, port of WinMDV
 *
 ************************************************************************/

#pragma once

#include <memory>

namespace xmdv {

class XmdvApp {
public:
    XmdvApp();
    ~XmdvApp();

    XmdvApp(const XmdvApp&) = delete;
    XmdvApp& operator=(const XmdvApp&) = delete;

    int run(int argc, char** argv);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace xmdv
