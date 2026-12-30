#include <gtk/gtk.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/stat.h>

#define OVPN_DIR "/home/usr/Documents/OpenVPN"
#define DATA_FILE "./vpn_gui-data.txt"
#define AUTH_FILE "/tmp/ovpn_auth.txt"
#define LOG_FILE "/tmp/openvpn.log"

GtkWidget *combo;
GtkWidget *status_label;
GtkWidget *entry_user;
GtkWidget *entry_pass;
GtkWidget *btn_prioritize;

gboolean is_managed_by_gui = FALSE;

void trim_newline(char *str) {
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
}

int find_in_combo(const char *target) {
    GtkTreeModel *model = gtk_combo_box_get_model(GTK_COMBO_BOX(combo));
    GtkTreeIter iter;
    gboolean valid = gtk_tree_model_get_iter_first(model, &iter);
    int idx = 0;

    while (valid) {
        gchar *str_data = NULL;
        gtk_tree_model_get(model, &iter, 0, &str_data, -1);
        if (str_data != NULL) {
            if (strcmp(str_data, target) == 0) {
                g_free(str_data);
                return idx;
            }
            g_free(str_data);
        }
        valid = gtk_tree_model_iter_next(model, &iter);
        idx++;
    }
    return -1;
}

gboolean detect_external_openvpn(char *out_config_path, size_t max_len) {
    DIR *proc = opendir("/proc");
    if (!proc) return FALSE;

    struct dirent *ent;
    gboolean found = FALSE;

    while ((ent = readdir(proc)) != NULL) {
        if (!isdigit(ent->d_name[0])) continue;

        char path[256];
        snprintf(path, sizeof(path), "/proc/%s/cmdline", ent->d_name);
        FILE *fp = fopen(path, "r");
        if (!fp) continue;

        char buf[2048];
        size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
        fclose(fp);

        if (n > 0) {
            buf[n] = '\0';
            const char *base = strrchr(buf, '/');
            base = base ? base + 1 : buf;

            if (strcmp(base, "openvpn") == 0) {
                found = TRUE;
                strcpy(out_config_path, "unknown");

                size_t pos = 0;
                while (pos < n) {
                    char *arg = &buf[pos];
                    size_t arg_len = strlen(arg);
                    if (strcmp(arg, "--config") == 0 && (pos + arg_len + 1) < n) {
                        char *cfg = &buf[pos + arg_len + 1];
                        strncpy(out_config_path, cfg, max_len - 1);
                        out_config_path[max_len - 1] = '\0';
                        break;
                    }
                    pos += arg_len + 1;
                }
                break;
            }
        }
    }
    closedir(proc);
    return found;
}

gboolean check_other_vpns(char *conflict_name, size_t max_len) {
    if (!is_managed_by_gui && system("pgrep -x openvpn > /dev/null") == 0) {
        snprintf(conflict_name, max_len, "外部の OpenVPN");
        return TRUE;
    }
    if (system("ip link show | grep -q 'wg[0-9]' 2>/dev/null") == 0) {
        snprintf(conflict_name, max_len, "WireGuard");
        return TRUE;
    }
    if (system("pgrep -x vpnclient > /dev/null") == 0) {
        snprintf(conflict_name, max_len, "SoftEther VPN");
        return TRUE;
    }
    if (system("pgrep -x openconnect > /dev/null || pgrep -x vpnc > /dev/null") == 0) {
        snprintf(conflict_name, max_len, "OpenConnect / VPNC");
        return TRUE;
    }
    return FALSE;
}

void sync_external_vpn() {
    if (is_managed_by_gui) return;

    char ext_cfg[512];
    if (detect_external_openvpn(ext_cfg, sizeof(ext_cfg))) {
        char display_name[512];

        if (strcmp(ext_cfg, "unknown") == 0) {
            strcpy(display_name, "unknown (外部起動)");
        } else {
            size_t dir_len = strlen(OVPN_DIR);
            if (strncmp(ext_cfg, OVPN_DIR, dir_len) == 0 && ext_cfg[dir_len] == '/') {
                strncpy(display_name, ext_cfg + dir_len + 1, sizeof(display_name) - 1);
            } else {
                strncpy(display_name, ext_cfg, sizeof(display_name) - 1);
            }
            display_name[sizeof(display_name) - 1] = '\0';
        }

        int idx = find_in_combo(display_name);
        if (idx == -1) {
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), display_name);
            idx = find_in_combo(display_name);
        }
        if (idx != -1) {
            gtk_combo_box_set_active(GTK_COMBO_BOX(combo), idx);
        }
    }
}

gboolean is_tun_up() {
    int ret = system("ip link show | grep -q 'tun[0-9]' 2>/dev/null || ifconfig | grep -q 'tun[0-9]' 2>/dev/null");
    return (ret == 0);
}

gboolean update_status(gpointer data) {
    if (gtk_widget_get_visible(btn_prioritize)) {
        return TRUE;
    }

    int proc_ret = system("pgrep -x openvpn > /dev/null");
    char conflict_name[64];

    if (proc_ret == 0) {
        sync_external_vpn();

        if (is_tun_up()) {
            if (is_managed_by_gui) {
                gtk_label_set_markup(GTK_LABEL(status_label),
                    "<span foreground='#008800' weight='bold'>状態: VPN 接続済み</span>");
            } else {
                gtk_label_set_markup(GTK_LABEL(status_label),
                    "<span foreground='#008800' weight='bold'>状態: 外部VPN 接続済み</span>");
            }
        } else {
            gtk_label_set_markup(GTK_LABEL(status_label),
                "<span foreground='#D97706' weight='bold'>状態: VPN 接続中...</span>");
        }
    } else if (check_other_vpns(conflict_name, sizeof(conflict_name))) {
        is_managed_by_gui = FALSE;
        char markup[256];
        snprintf(markup, sizeof(markup),
            "<span foreground='#0066CC' weight='bold'>状態: 他クライアント稼働中 (%s)</span>", conflict_name);
        gtk_label_set_markup(GTK_LABEL(status_label), markup);
    } else {
        is_managed_by_gui = FALSE;
        gtk_label_set_markup(GTK_LABEL(status_label),
            "<span foreground='#CC0000' weight='bold'>状態: 未接続</span>");
    }
    return TRUE;
}

void save_settings(const char *filename, const char *user, const char *pass) {
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp != NULL) {
        fprintf(fp, "%s\n%s\n%s\n", filename, user, pass);
        fclose(fp);
        chmod(DATA_FILE, 0600);
    }
}

void load_ovpn_and_settings() {
    char saved_file[256] = "";
    char saved_user[256] = "";
    char saved_pass[256] = "";

    FILE *fp = fopen(DATA_FILE, "r");
    if (fp != NULL) {
        if (fgets(saved_file, sizeof(saved_file), fp)) trim_newline(saved_file);
        if (fgets(saved_user, sizeof(saved_user), fp)) trim_newline(saved_user);
        if (fgets(saved_pass, sizeof(saved_pass), fp)) trim_newline(saved_pass);
        fclose(fp);

        gtk_entry_set_text(GTK_ENTRY(entry_user), saved_user);
        gtk_entry_set_text(GTK_ENTRY(entry_pass), saved_pass);
    }

    DIR *d = opendir(OVPN_DIR);
    struct dirent *dir;
    int index = 0;
    int active_index = 0;

    if (d) {
        while ((dir = readdir(d)) != NULL) {
            if (strstr(dir->d_name, ".ovpn")) {
                gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), dir->d_name);
                if (strlen(saved_file) > 0 && strcmp(dir->d_name, saved_file) == 0) {
                    active_index = index;
                }
                index++;
            }
        }
        closedir(d);
    }

    if (strlen(saved_file) > 0 && find_in_combo(saved_file) == -1 && saved_file[0] == '/') {
        if (access(saved_file, F_OK) == 0) {
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), saved_file);
            active_index = index;
        }
    }

    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), active_index);
}

void execute_vpn_connect() {
    gchar *filename = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(combo));
    if (filename == NULL) return;

    if (strcmp(filename, "unknown (外部起動)") == 0) {
        gtk_label_set_markup(GTK_LABEL(status_label),
            "<span foreground='#CC0000' weight='bold'>エラー: 有効な.ovpnファイルを選択してください</span>");
        g_free(filename);
        return;
    }

    gtk_widget_hide(btn_prioritize);

    is_managed_by_gui = TRUE;
    char cmd[1024];
    char full_config_path[512];
    const char *user = gtk_entry_get_text(GTK_ENTRY(entry_user));
    const char *pass = gtk_entry_get_text(GTK_ENTRY(entry_pass));

    if (filename[0] == '/') {
        snprintf(full_config_path, sizeof(full_config_path), "%s", filename);
    } else {
        snprintf(full_config_path, sizeof(full_config_path), "%s/%s", OVPN_DIR, filename);
    }

    save_settings(filename, user, pass);

    system("killall openvpn 2>/dev/null");
    system("killall openconnect vpnc 2>/dev/null");
    usleep(500000);
    system("modprobe tun 2>/dev/null");

    gtk_label_set_markup(GTK_LABEL(status_label),
        "<span foreground='#D97706' weight='bold'>状態: VPN 接続中...</span>");

    if (strlen(user) > 0 && strlen(pass) > 0) {
        FILE *fp = fopen(AUTH_FILE, "w");
        if (fp != NULL) {
            fprintf(fp, "%s\n%s\n", user, pass);
            fclose(fp);
            chmod(AUTH_FILE, 0600);

            snprintf(cmd, sizeof(cmd),
                     "openvpn --daemon --log \"%s\" --data-ciphers AES-256-GCM:AES-128-GCM:AES-128-CBC --config \"%s\" --auth-user-pass \"%s\"",
                     LOG_FILE, full_config_path, AUTH_FILE);
        }
    } else {
        snprintf(cmd, sizeof(cmd),
                 "openvpn --daemon --log \"%s\" --data-ciphers AES-256-GCM:AES-128-GCM:AES-128-CBC --config \"%s\"",
                 LOG_FILE, full_config_path);
    }

    system(cmd);
    g_free(filename);
}
void on_connect_clicked(GtkWidget *widget, gpointer data) {
    char conflict_name[64];

    if (check_other_vpns(conflict_name, sizeof(conflict_name))) {
        char warn_msg[256];
        snprintf(warn_msg, sizeof(warn_msg),
            "<span foreground='#CC0000' weight='bold'>警告: %s が稼働中です</span>", conflict_name);
        gtk_label_set_markup(GTK_LABEL(status_label), warn_msg);

        gtk_widget_show(btn_prioritize);
        return;
    }

    execute_vpn_connect();
}

void on_prioritize_clicked(GtkWidget *widget, gpointer data) {
    execute_vpn_connect();
}

void on_disconnect_clicked(GtkWidget *widget, gpointer data) {
    gtk_widget_hide(btn_prioritize);
    is_managed_by_gui = FALSE;
    system("killall openvpn 2>/dev/null");
    remove(AUTH_FILE);
    update_status(NULL);
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "SliTaz OpenVPN GUI");
    gtk_window_set_default_size(GTK_WINDOW(window), 380, 260);
    gtk_container_set_border_width(GTK_CONTAINER(window), 15);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vbox = gtk_vbox_new(FALSE, 10);
    gtk_container_add(GTK_CONTAINER(window), vbox);

    status_label = gtk_label_new("");
    gtk_box_pack_start(GTK_BOX(vbox), status_label, FALSE, FALSE, 0);

    btn_prioritize = gtk_button_new_with_label("⚡ このクライアントを優先 (強制切替)");
    g_signal_connect(btn_prioritize, "clicked", G_CALLBACK(on_prioritize_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(vbox), btn_prioritize, FALSE, FALSE, 0);

    combo = gtk_combo_box_text_new();
    gtk_box_pack_start(GTK_BOX(vbox), combo, FALSE, FALSE, 0);

    GtkWidget *hbox_user = gtk_hbox_new(FALSE, 5);
    GtkWidget *lbl_user = gtk_label_new("ユーザー名:");
    gtk_widget_set_size_request(lbl_user, 90, -1);
    entry_user = gtk_entry_new();
    gtk_box_pack_start(GTK_BOX(hbox_user), lbl_user, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_user), entry_user, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_user, FALSE, FALSE, 0);

    GtkWidget *hbox_pass = gtk_hbox_new(FALSE, 5);
    GtkWidget *lbl_pass = gtk_label_new("パスワード:");
    gtk_widget_set_size_request(lbl_pass, 90, -1);
    entry_pass = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(entry_pass), FALSE);
    gtk_box_pack_start(GTK_BOX(hbox_pass), lbl_pass, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_pass), entry_pass, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_pass, FALSE, FALSE, 0);

    load_ovpn_and_settings();

    GtkWidget *hbox_btn = gtk_hbox_new(TRUE, 10);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_btn, FALSE, FALSE, 5);

    GtkWidget *btn_conn = gtk_button_new_with_label("接続 (Connect)");
    g_signal_connect(btn_conn, "clicked", G_CALLBACK(on_connect_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox_btn), btn_conn, TRUE, TRUE, 0);

    GtkWidget *btn_disc = gtk_button_new_with_label("切断 (Disconnect)");
    g_signal_connect(btn_disc, "clicked", G_CALLBACK(on_disconnect_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox_btn), btn_disc, TRUE, TRUE, 0);

    gtk_widget_show_all(window);
    gtk_widget_hide(btn_prioritize);

    update_status(NULL);
    g_timeout_add_seconds(2, update_status, NULL);

    gtk_main();
    return 0;
}

// gcc /home/usr/Documents/Original-Application/vpn_gui.c -o vpn_gui `pkg-config --cflags --libs gtk+-2.0`
// ./vpn_gui

