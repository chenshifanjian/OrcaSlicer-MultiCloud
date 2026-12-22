// SPDX-License-Identifier: AGPL-3.0-only
#include "SnapPane.hpp"
#include <wx/app.h>
#include <wx/frame.h>
#include <cstdio>
class Check: public wxApp {
    int result=1, loads=0;
    wxString first;
public:
    bool OnInit() override {
        auto* frame=new wxFrame(nullptr,wxID_ANY,"MultiCloud test");
        auto* pane=new SnapPane(frame,argv[1],[]{return true;},[this]{ ExitMainLoop(); });
        pane->Bind(wxEVT_WEBVIEW_LOADED,[=](wxWebViewEvent& e){
            if(!e.GetURL().StartsWith("http://127.0.0.1:")) return;
            if(++loads==1) {
                first=e.GetURL(); std::puts("device loaded");
                CallAfter([pane]{pane->Open(false);});
            } else if(loads==2 && first!=e.GetURL() && wxTopLevelWindows.size()==1) {
                std::puts("account loaded in same window"); result=0; ExitMainLoop();
            }
        });
        frame->Show(); pane->Open(true); return true;
    }
    int OnRun() override {wxApp::OnRun(); return result;}
};
wxIMPLEMENT_APP(Check);
