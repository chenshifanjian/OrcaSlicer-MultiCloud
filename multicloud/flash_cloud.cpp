// SPDX-License-Identifier: AGPL-3.0-only
// Build against Flashforge's 1.7.9 header and wrapper. No copied login state.
#include <gtk/gtk.h>
#include <string>
#include <memory>
#include "FlashNetworkIntfc.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <nlohmann/json.hpp>
#include <unistd.h>

// flash_cloud_ipc uses inherited stdin/stdout pipes. Secrets never enter files or argv.
namespace flash_ipc {
// Matches the vendor non-Windows request headers. Linux acceptance still needs an online test.
constexpr long long FLASH_APP_ID = 31;
constexpr long long FLASH_PLAT_ID = 15;
}

struct Window {
    fnet::FlashNetworkIntfc& sdk;
    GtkWidget *phone, *code, *send, *login, *status, *window;
    bool working = false;
    bool closed = false;
};
struct Request {
    Window *ui;
    bool send;
    std::string phone, code, result;
    bool success = false;
};
static void execute(GTask *task, gpointer, gpointer data, GCancellable*) {
    auto &r = *static_cast<Request*>(data);
    auto &api = r.ui->sdk;
    char *message = nullptr;
    fnet_token_data_t *session = nullptr;
    int rc = r.send ? api.sendSMSCode(r.phone.c_str(), "zh", &message, 12000) :
        api.getTokenBySMSCode(r.phone.c_str(), r.code.c_str(), "zh", &session, &message, 12000);
    if (message) api.freeString(message);
    if (rc) r.result = "请求未完成，原厂 SDK 返回码：" + std::to_string(rc);
    else if (r.send) r.result = "验证码已请求，请在本窗口输入。";
    else if (!session || !session->accessToken) r.result = "未获得授权";
    else {
        fnet_wan_dev_info_t *devices = nullptr;
        int count = 0;
        gchar *id = g_uuid_string_random();
        std::string client = std::string("pc_multicloud_") + id;
        g_free(id);
        rc = api.getWanDevList(client.c_str(), session->accessToken, 31, 15, &devices, &count, 15000);
        if (rc || count < 0 || (count && !devices)) r.result = "设备列表不可用：" + std::to_string(rc);
        else {
            r.success = true;
            r.result = "云端设备快照 · " + std::to_string(count) + " 台";
            for (int i=0; i<count; ++i) {
                const auto &d = devices[i];
                r.result += "\n";
                for (auto text : {d.name, d.model, d.status}) {
                    if (text && g_utf8_validate(text,-1,nullptr)) r.result += std::string(text)+"   ";
                }
            }
        }
        if (devices) api.freeWanDevList(devices,count);
    }
    if (session) api.freeToken(session);
    g_task_return_boolean(task, TRUE);
}
static void done(GObject*, GAsyncResult *res, gpointer user) {
    std::unique_ptr<Request> r(static_cast<Request*>(user));
    g_task_propagate_boolean(G_TASK(res), nullptr);
    auto &ui = *r->ui;
    ui.working = false;
    if (ui.closed) { gtk_main_quit(); return; }
    gtk_label_set_text(GTK_LABEL(ui.status), r->result.c_str());
    gtk_widget_set_sensitive(ui.send, !r->success);
    gtk_widget_set_sensitive(ui.login, !r->success);
}
static void clicked(GtkWidget *btn, gpointer data) {
    auto &ui = *static_cast<Window*>(data);
    if (ui.working) return;
    std::string phone = gtk_entry_get_text(GTK_ENTRY(ui.phone));
    std::string code = gtk_entry_get_text(GTK_ENTRY(ui.code));
    bool send = btn==ui.send;
    if (phone.empty() || (!send && code.empty())) {
        gtk_label_set_text(GTK_LABEL(ui.status), "请先填写手机号或验证码"); return;
    }
    if (send) {
        auto dlg=gtk_message_dialog_new(GTK_WINDOW(ui.window), GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION,
            GTK_BUTTONS_OK_CANCEL,"向所填号码申请一条闪铸验证码？");
        int choice=gtk_dialog_run(GTK_DIALOG(dlg)); gtk_widget_destroy(dlg);
        if (choice!=GTK_RESPONSE_OK) return;
    }
    gtk_entry_set_text(GTK_ENTRY(ui.code), "");
    ui.working = true;
    gtk_widget_set_sensitive(ui.send,FALSE); gtk_widget_set_sensitive(ui.login,FALSE);
    gtk_label_set_text(GTK_LABEL(ui.status), "正在请求闪铸云…");
    auto *r = new Request{&ui,send,phone,send ? "" : code,""};
    auto *task = g_task_new(nullptr,nullptr,done,r);
    g_task_set_task_data(task,r,nullptr);
    g_task_run_in_thread(task,execute); g_object_unref(task);
}
static void close_window(GtkWidget*, gpointer data) {
    auto &ui = *static_cast<Window*>(data);
    ui.closed = true;
    if (!ui.working) gtk_main_quit();
}
int embedded_flashforge_main(int argc, char **argv);

int main(int argc, char **argv) {
    if (argc==4 && std::string(argv[3])=="--ipc") return embedded_flashforge_main(argc, argv);
    if (argc!=3) return 2;
    const fnet_log_settings_t logs{g_get_user_cache_dir(),1,FNET_LOG_LEVEL_OFF};
    fnet::FlashNetworkIntfc sdk(argv[1],argv[2],logs);
    if (!sdk.isOk()) return 3;
    gtk_init(&argc,&argv);
    auto *w = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(w),"OrcaSlicer MultiCloud · 闪铸云");
    gtk_window_set_default_size(GTK_WINDOW(w),460,380);
    auto *box = gtk_box_new(GTK_ORIENTATION_VERTICAL,12);
    gtk_container_set_border_width(GTK_CONTAINER(box),24);
    gtk_container_add(GTK_CONTAINER(w),box);
    Window ui{sdk,gtk_entry_new(),gtk_entry_new(),gtk_button_new_with_label("获取验证码"),
        gtk_button_new_with_label("授权并读取云端设备"),gtk_label_new("未登录"),w};
    gtk_entry_set_placeholder_text(GTK_ENTRY(ui.phone),"手机号");
    gtk_entry_set_placeholder_text(GTK_ENTRY(ui.code),"短信验证码");
    gtk_entry_set_visibility(GTK_ENTRY(ui.code),FALSE);
    gtk_label_set_line_wrap(GTK_LABEL(ui.status),TRUE);
    for (auto *c : {gtk_label_new("MultiCloud 测试界面 · 调用闪铸官方 SDK\n仅本次读取列表，不保存登录状态，不打印。"),ui.phone,ui.send,ui.code,ui.login,ui.status})
        gtk_box_pack_start(GTK_BOX(box),c,FALSE,FALSE,0);
    for (auto *button : {ui.send,ui.login}) g_signal_connect(button,"clicked",G_CALLBACK(clicked),&ui);
    g_signal_connect(w,"destroy",G_CALLBACK(close_window),&ui);
    gtk_widget_show_all(w);
    if (g_getenv("MC_OFFLINE_TEST")) {
        gtk_button_clicked(GTK_BUTTON(ui.login));
        if (std::string(gtk_label_get_text(GTK_LABEL(ui.status))) != "请先填写手机号或验证码") return 4;
        g_print("Flash SDK and blank-input guard OK\n"); return 0;
    }
    gtk_main(); return 0;
}

int embedded_flashforge_main(int argc, char **argv) {
    using json = nlohmann::json;
    const fnet_log_settings_t logs{g_get_user_cache_dir(),1,FNET_LOG_LEVEL_OFF};
    fnet::FlashNetworkIntfc sdk(argv[1], argv[2], logs);
    if (!sdk.isOk()) return 3;
    // The wrapper constructor initializes once and its destructor uninitializes.
    fnet_token_data_t *session = nullptr;
    gchar *uuid=g_uuid_string_random();
    const std::string client=std::string("pc_multicloud_")+uuid; g_free(uuid);
    auto emit=[](const json& reply){std::cout << "MC_FLASH " << reply.dump() << std::endl;};
    auto clean=[](const char* p){return p && g_utf8_validate(p,-1,nullptr) ? std::string(p).substr(0,512) : std::string();};
    auto list=[&](json& reply){
        if(!session){reply["message"]="尚未登录";return;}
        fnet_wan_dev_info_t* ds=nullptr;int count=0;
        int rc=sdk.getWanDevList(client.c_str(),session->accessToken,
            flash_ipc::FLASH_APP_ID,flash_ipc::FLASH_PLAT_ID,&ds,&count,15000);
        reply["ok"]=rc==0 && count>=0 && count<=1000 && (!count || ds);
        reply["devices"]=json::array();
        if(reply["ok"]==true){
            for(int i=0;i<count;++i)reply["devices"].push_back({{"name",clean(ds[i].name)},{"model",clean(ds[i].model)},{"status",clean(ds[i].status)}});
            reply["message"]="设备列表已更新";
        }else reply["message"]="设备列表不可用，代码 "+std::to_string(rc);
        if(ds)sdk.freeWanDevList(ds,count);
    };
    emit({{"event","ready"},{"ok",true}});
    std::string line;
    while(std::getline(std::cin,line)){
        if(line.size()>4096)break;
        json req=json::parse(line,nullptr,false);
        if(req.is_discarded() || !req.is_object()) {emit({{"ok",false},{"message","无效请求"}});continue;}
        json reply={{"ok",false}};
        try {
            const auto action=req.value("action",std::string());
            if(action=="close")break;
            if(action=="status") {reply["ok"]=true;reply["message"]=session?"已登录":"请在账号页登录";}
            else if(action=="logout") {if(session){sdk.freeToken(session);session=nullptr;}reply["ok"]=true;reply["message"]="本机会话已清除";reply["devices"]=json::array();}
            else if(action=="refresh")list(reply);
            else if(action=="login" || action=="send_sms"){
                const auto phone=req.value("phone",std::string()),code=req.value("code",std::string());
                const bool digits=!phone.empty() && phone.size()<=20 && phone.find_first_not_of("+0123456789")==std::string::npos;
                if(!digits || (action=="login" && (code.empty() || code.size()>12 || code.find_first_not_of("0123456789")!=std::string::npos)))reply["message"]="请输入有效手机号和验证码";
                else {
                    char* msg=nullptr;
                    if(action=="send_sms"){
                        int rc=sdk.sendSMSCode(phone.c_str(),"zh",&msg,12000);
                        reply["ok"]=rc==0;reply["message"]=rc==0?"验证码已请求":"验证码请求失败，代码 "+std::to_string(rc);
                    }else {
                        fnet_token_data_t* tok=nullptr;
                        int rc=sdk.getTokenBySMSCode(phone.c_str(),code.c_str(),"zh",&tok,&msg,12000);
                        if(rc || !tok || !tok->accessToken){if(tok)sdk.freeToken(tok);reply["message"]="登录失败，代码 "+std::to_string(rc);}
                        else {if(session)sdk.freeToken(session);session=tok;list(reply);}
                    }
                    if(msg)sdk.freeString(msg);
                }
            }else reply["message"]="未知动作";
        }catch(const json::exception&){reply["message"]="无效请求字段";}
        req.clear();line.clear();
        reply["authenticated"]=session!=nullptr;
        emit(reply);
    }
    if(session)sdk.freeToken(session);
    return 0;
}
