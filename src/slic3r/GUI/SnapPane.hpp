// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <wx/panel.h>
#include <wx/process.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/stream.h>
#include <wx/timer.h>
#include <wx/webview.h>
#include <functional>

// Local Gateway owns its account. Do not install Orca's script-message bridge here.
class SnapPane final : public wxPanel {
    wxTimer clock{this};
    wxProcess* child = nullptr;
    wxWebView* view = nullptr;
    wxStaticText* label;
    wxString script, origin, devices, account;
    std::string buffer;
    bool wantDevices = true;
    int ticks = 0;
    std::function<bool()> permitted;
    std::function<void()> denied;
    void fail() {
        Stop();
        label->SetLabel(wxString::FromUTF8("快造云不可用，请关闭旧测试窗口、检查组件后重试。"));
        label->Show(); Layout();
    }
    void poll() {
        if (!permitted()) { Stop(); denied(); return; }
        if (view) return;
        if (!child || ++ticks > 900) { fail(); return; }
        while (child->IsInputAvailable() && buffer.size()<4200) {
            auto* in=child->GetInputStream();
            char bytes[512]; in->Read(bytes,sizeof bytes);
            if (!in->LastRead()) break;
            buffer.append(bytes,in->LastRead());
        }
        if (buffer.size()>=4200) { fail(); return; }
        auto split=buffer.find('\n');
        if (split==std::string::npos || buffer.find('\n',split+1)==std::string::npos) return;
        devices=wxString::FromUTF8(buffer.substr(0,split).c_str());
        account=wxString::FromUTF8(buffer.substr(split+1,buffer.size()-split-2).c_str());
        wxString rest;
        unsigned long port=0;
        if (!devices.StartsWith("http://127.0.0.1:",&rest) || !rest.Contains("/") ||
            !rest.BeforeFirst('/').IsNumber() || !rest.BeforeFirst('/').ToULong(&port) || port==0 || port>65535) { fail(); return; }
        origin=wxString::Format("http://127.0.0.1:%lu/",port);
        if (!devices.StartsWith(origin) || !account.StartsWith(origin)) { fail(); return; }
        view=wxWebView::New(this,wxID_ANY,"about:blank");
        if (!view) { fail(); return; }
        view->Bind(wxEVT_WEBVIEW_NAVIGATING,[this](wxWebViewEvent& e){
            if (e.GetURL()!="about:blank" && !e.GetURL().StartsWith(origin)) e.Veto();
        });
        view->Bind(wxEVT_WEBVIEW_NEWWINDOW,[](wxWebViewEvent& e){e.Veto();});
        label->Hide(); GetSizer()->Add(view,1,wxEXPAND); Layout();
        clock.Start(500); view->LoadURL(wantDevices ? devices : account);
    }
public:
    SnapPane(wxWindow* parent,const wxString& path,std::function<bool()> check,std::function<void()> close)
        :wxPanel(parent),script(path),permitted(check),denied(close) {
        SetSizer(new wxBoxSizer(wxVERTICAL));
        label=new wxStaticText(this,wxID_ANY,wxEmptyString);
        GetSizer()->Add(label,0,wxALL,16);
        Bind(wxEVT_TIMER,[this](wxTimerEvent&){poll();},clock.GetId());
        Bind(wxEVT_END_PROCESS,[this](wxProcessEvent& e){
            if(child && child->GetPid()==e.GetPid()){delete child;child=nullptr;fail();}
        });
    }
    void Open(bool device) {
        if (!permitted()) {Stop(); denied();return;}
        wantDevices=device;
        if (view) {view->LoadURL(device ? devices : account);return;}
        if (child) return;
        label->SetLabel(wxString::FromUTF8("正在连接快造云…")); label->Show(); Layout();
        const wchar_t* args[]={L"/usr/bin/python3",L"-IB",script.wc_str(),L"--embedded",nullptr};
        child=new wxProcess(this); child->Redirect();
        if(wxExecute(args,wxEXEC_ASYNC,child)<=0){delete child;child=nullptr;fail();return;}
        clock.Start(100);
    }
    void Stop() {
        clock.Stop(); ticks=0; buffer.clear();
        if(view){GetSizer()->Detach(view);view->Hide();view->Destroy();view=nullptr;}
        if(child){child->Detach();child->CloseOutput();child=nullptr;}
    }
    ~SnapPane() override {Stop();}
};
