// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <wx/panel.h>
#include <wx/process.h>
#include <wx/button.h>
#include <wx/textctrl.h>
#include <wx/listbox.h>
#include <wx/stattext.h>
#include <wx/sizer.h>
#include <wx/timer.h>
#include <wx/stream.h>
#include <wx/msgdlg.h>
#include <nlohmann/json.hpp>
#include <functional>

// Only the native pane handles user credentials. The SDK worker receives them over stdin.
class FlashPane final : public wxPanel
{
    wxTimer timer{this};
    wxProcess* worker{nullptr};
    wxString binary, library, settings;
    wxTextCtrl *phone, *code;
    wxButton *sms, *login, *refresh, *logout;
    wxStaticText* status;
    wxListBox* devices;
    std::string buffer;
    bool ready = false, busy = false, authenticated = false;
    std::function<bool()> permitted;
    std::function<void()> denied;
    void controls()
    {
        sms->Enable(ready && !busy && !authenticated);
        login->Enable(ready && !busy && !authenticated);
        refresh->Enable(ready && !busy && authenticated);
        logout->Enable(ready && !busy && authenticated);
    }
    void send(nlohmann::json request)
    {
        if (!permitted()) {
            Stop();
            denied();
            return;
        }
        if (!worker || !ready || busy)
            return;
        auto data = request.dump() + "\n";
        worker->GetOutputStream()->Write(data.data(), data.size());
        busy = true;
        controls();
        status->SetLabel(wxString::FromUTF8("正在请求闪铸云…"));
    }
    void poll()
    {
        if (!permitted()) {
            Stop();
            denied();
            return;
        }
        if (!worker)
            return;
        // Drain diagnostics without exposing SDK messages or credentials in the UI.
        if (worker->IsErrorAvailable()) {
            char bytes[1024];
            worker->GetErrorStream()->Read(bytes, sizeof bytes);
        }
        while (worker && worker->IsInputAvailable()) {
            char bytes[1024];
            auto* in = worker->GetInputStream();
            in->Read(bytes, sizeof bytes);
            if (!in->LastRead())
                break;
            buffer.append(bytes, in->LastRead());
            if (buffer.size() > 1048576) {
                Stop();
                status->SetLabel("SDK response exceeded limit");
                return;
            }
            size_t end;
            while ((end = buffer.find('\n')) != std::string::npos) {
                auto line = buffer.substr(0, end);
                buffer.erase(0, end + 1);
                if (line.rfind("MC_FLASH ", 0) != 0)
                    continue;
                auto reply = nlohmann::json::parse(line.substr(9), nullptr, false);
                if (!reply.is_object())
                    continue;
                try {
                    if (reply.value("event", std::string()) == "ready") {
                        ready = true;
                        status->SetLabel(wxString::FromUTF8("请在账号页登录"));
                    } else {
                        busy          = false;
                        authenticated = reply.value("authenticated", false);
                        status->SetLabel(wxString::FromUTF8(reply.value("message", std::string()).c_str()));
                        if (reply.contains("devices") && reply["devices"].is_array()) {
                            devices->Clear();
                            for (const auto& d : reply["devices"]) {
                                auto row = d.value("name", std::string()) + "   " + d.value("model", std::string()) + "   " +
                                           d.value("status", std::string());
                                devices->Append(wxString::FromUTF8(row.c_str()));
                            }
                        }
                    }
                } catch (const nlohmann::json::exception&) {
                    Stop();
                    status->SetLabel("Invalid SDK response");
                    return;
                }
                controls();
            }
        }
    }

public:
    FlashPane(wxWindow* parent,
              const wxString& executable,
              const wxString& lib,
              const wxString& dat,
              std::function<bool()> check,
              std::function<void()> close)
        : wxPanel(parent), binary(executable), library(lib), settings(dat), permitted(check), denied(close)
    {
        auto* layout = new wxBoxSizer(wxVERTICAL);
        SetSizer(layout);
        phone = new wxTextCtrl(this, wxID_ANY);
        code  = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PASSWORD);
        phone->SetName("flash-phone");
        code->SetName("flash-code");
        sms = new wxButton(this, wxID_ANY, wxString::FromUTF8("获取验证码"));
        sms->SetName("flash-sms");
        login = new wxButton(this, wxID_ANY, wxString::FromUTF8("登录"));
        login->SetName("flash-login");
        refresh = new wxButton(this, wxID_ANY, wxString::FromUTF8("刷新设备"));
        logout  = new wxButton(this, wxID_ANY, wxString::FromUTF8("清除本机会话"));
        status  = new wxStaticText(this, wxID_ANY, wxString::FromUTF8("闪铸云 · 尚未登录"));
        status->SetName("flash-status");
        devices = new wxListBox(this, wxID_ANY);
        layout->Add(new wxStaticText(this, wxID_ANY, wxString::FromUTF8("闪铸账号与设备")), 0, wxALL, 12);
        layout->Add(new wxStaticText(this, wxID_ANY, wxString::FromUTF8("手机号")), 0, wxLEFT, 12);
        layout->Add(phone, 0, wxEXPAND | wxALL, 12);
        layout->Add(sms, 0, wxLEFT, 12);
        layout->Add(new wxStaticText(this, wxID_ANY, wxString::FromUTF8("短信验证码")), 0, wxLEFT | wxTOP, 12);
        layout->Add(code, 0, wxEXPAND | wxALL, 12);
        auto* buttons = new wxBoxSizer(wxHORIZONTAL);
        for (auto* b : {login, refresh, logout})
            buttons->Add(b, 0, wxRIGHT, 8);
        layout->Add(buttons, 0, wxALL, 12);
        layout->Add(status, 0, wxEXPAND | wxALL, 12);
        layout->Add(devices, 1, wxEXPAND | wxALL, 12);
        sms->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (phone->IsEmpty()) {
                status->SetLabel(wxString::FromUTF8("请填写手机号"));
                return;
            }
            if (wxMessageBox(wxString::FromUTF8("向所填手机号申请一条闪铸验证码？"), "MultiCloud", wxYES_NO | wxICON_QUESTION, this) !=
                wxYES)
                return;
            send({{"action", "send_sms"}, {"phone", phone->GetValue().ToStdString()}});
        });
        login->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (phone->IsEmpty() || code->IsEmpty()) {
                status->SetLabel(wxString::FromUTF8("请输入手机号和验证码"));
                return;
            }
            send({{"action", "login"}, {"phone", phone->GetValue().ToStdString()}, {"code", code->GetValue().ToStdString()}});
            code->Clear();
        });
        refresh->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { send({{"action", "refresh"}}); });
        logout->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { send({{"action", "logout"}}); });
        Bind(wxEVT_TIMER, [this](wxTimerEvent&) { poll(); }, timer.GetId());
        Bind(wxEVT_END_PROCESS, [this](wxProcessEvent& e) {
            if (worker && worker->GetPid() == e.GetPid()) {
                delete worker;
                worker = nullptr;
                ready = busy = authenticated = false;
                controls();
                status->SetLabel(wxString::FromUTF8("闪铸云组件已退出，请重试"));
            }
        });
        controls();
    }
    void Open(bool devicesPage)
    {
        if (!permitted()) {
            Stop();
            denied();
            return;
        }
        Show();
        if (!worker) {
            const wchar_t* args[] = {binary.wc_str(), library.wc_str(), settings.wc_str(), L"--ipc", nullptr};
            worker                = new wxProcess(this);
            worker->Redirect();
            if (wxExecute(args, wxEXEC_ASYNC, worker) <= 0) {
                delete worker;
                worker = nullptr;
                status->SetLabel(wxString::FromUTF8("闪铸 SDK 无法启动"));
                return;
            }
            timer.Start(100);
        }
        if (devicesPage)
            devices->SetFocus();
        else
            phone->SetFocus();
    }
    void Stop()
    {
        timer.Stop();
        if (worker) {
            auto* old = worker;
            worker    = nullptr;
            old->CloseOutput();
            old->Detach();
        }
        ready = busy = authenticated = false;
        buffer.clear();
        code->Clear();
        phone->Clear();
        devices->Clear();
        controls();
    }
    ~FlashPane() override { Stop(); }
};
