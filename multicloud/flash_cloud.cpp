// SPDX-License-Identifier: AGPL-3.0-only
// Build against Flashforge's 1.7.9 header and wrapper. No copied login state.
#include <gtk/gtk.h>
#include <string>
#include <memory>
#include "FlashNetworkIntfc.h"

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
int main(int argc, char **argv) {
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
