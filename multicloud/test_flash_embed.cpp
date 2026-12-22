// SPDX-License-Identifier: AGPL-3.0-only
#include "FlashPane.hpp"
#include <wx/app.h>
#include <wx/frame.h>
#include <cstdio>
class CheckFlash : public wxApp
{
    wxTimer watchdog{this};
    int result = 1, attempts = 0;

public:
    bool OnInit() override
    {
        auto* frame = new wxFrame(nullptr, wxID_ANY, "MultiCloud embedded SDK test");
        auto* pane  = new FlashPane(frame, argv[1], argv[2], argv[3], [] { return true; }, [] {});
        frame->Show();
        pane->Open(false);
        Bind(
            wxEVT_TIMER,
            [=](wxTimerEvent&) {
                auto* button = dynamic_cast<wxButton*>(wxWindow::FindWindowByName("flash-login", pane));
                auto* label  = dynamic_cast<wxStaticText*>(wxWindow::FindWindowByName("flash-status", pane));
                if (button && button->IsEnabled()) {
                    wxCommandEvent click(wxEVT_BUTTON, button->GetId());
                    button->GetEventHandler()->ProcessEvent(click);
                    if (label->GetLabel() == wxString::FromUTF8("请输入手机号和验证码") && wxTopLevelWindows.size() == 1) {
                        std::puts("Flash SDK ready inside one wx window; empty login rejected without network");
                        result = 0;
                        watchdog.Stop();
                        frame->Destroy();
                        ExitMainLoop();
                    }
                }
                if (++attempts > 100) {
                    watchdog.Stop();
                    frame->Destroy();
                    ExitMainLoop();
                }
            },
            watchdog.GetId());
        watchdog.Start(100);
        return true;
    }
    int OnRun() override
    {
        wxApp::OnRun();
        return result;
    }
};
wxIMPLEMENT_APP(CheckFlash);
