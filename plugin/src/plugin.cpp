// SPDX-License-Identifier: MPL-2.0
// KHARAYO as a CLAP plug-in: every setting of the FM-1 is a parameter (automation, and the knobs follow the device), and its window is
// the web editor, served from inside the .so, talking to the FM-1 through the plug-in's line (link.h) on the second USB MIDI port.
#include <clap/clap.h>
#include <gtk/gtk.h>
#include <gtk/gtkx.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "choc/gui/choc_WebView.h"
#include "assets.h"
#include "link.h"
#include "params.gen.h"

static const int kNP = sizeof kParams / sizeof kParams[0];
static const clap_id kSendParam = 1000;          // "Send to FM-1 when the project opens"

static const char *kFeatures[] = {CLAP_PLUGIN_FEATURE_NOTE_EFFECT, CLAP_PLUGIN_FEATURE_UTILITY, nullptr};
static const clap_plugin_descriptor_t kDesc = {CLAP_VERSION, "dev.ancodia.kharayo", "KHARAYO", "ancodia", "https://github.com/ancodia/kharayo", "", "",
                                               "0.1", "The KHARAYO FM-1's settings as parameters, and its editor", kFeatures};

// KHARAYO_DEBUG=1: every setting the plug-in sends to the FM-1, and where it came from, in $XDG_RUNTIME_DIR/kharayo-plugin.log (a DAW hides stderr)
static void dbg(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void dbg(const char *fmt, ...) {
    if (!getenv("KHARAYO_DEBUG")) return;
    const char *rt = getenv("XDG_RUNTIME_DIR");
    std::string path = std::string(rt ? rt : "/tmp") + "/kharayo-plugin.log";
    FILE *f = fopen(path.c_str(), "a"); if (!f) return;
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap); fputc('\n', f); fclose(f);
}
static const char *pname(int i) { for (int k = 0; k < kNP; k++) if (kParams[k].i == i) return kParams[k].name; return "?"; }

static uint32_t now_ms() {
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
static void put2(std::vector<uint8_t> &o, int v) { o.push_back((v >> 7) & 0x7F); o.push_back(v & 0x7F); }
static void put3(std::vector<uint8_t> &o, int v) { unsigned u = v + (1 << 20); o.push_back((u >> 14) & 0x7F); o.push_back((u >> 7) & 0x7F); o.push_back(u & 0x7F); }
static int get2(const uint8_t *b) { return (b[0] << 7) | b[1]; }
static int get3(const uint8_t *b) { return (int)((b[0] << 14) | (b[1] << 7) | b[2]) - (1 << 20); }
static bool ours(const std::vector<uint8_t> &f) { return f.size() >= 5 && f[0] == 0xF0 && f[1] == 0x7D && f[2] == 0x41; }

struct Kharayo {
    const clap_host_t *host;
    clap_plugin_t plugin;
    Link link;
    int index_of[kTotal + 1];                    // parameter id -> kParams index (or -1)
    std::atomic<int32_t> val[kTotal];            // the device's settings as last known
    std::atomic<int32_t> out_val[kTotal];        // for the host: what to report next
    std::atomic<uint8_t> out_flag[kTotal];       // 0 none, 1 a value, 2 a value with a gesture (the editor's change)
    std::atomic<bool> any_out{false};
    std::atomic<int32_t> send_on_open{0};
    struct Ev { int id; int v; };
    Ev ring[1024]; std::atomic<uint32_t> rh{0}, rt{0};   // host automation -> the main thread (one writer, one reader)
    std::map<int, int> pending_set;              // settings to send, the last value of each
    std::map<int, const char *> pending_src;     // where each came from (for the debug log)
    std::vector<int> listed;                     // the settings the host sees: kParams' indexes, without the FM-1's own setup
    bool host_sees(int id) const { return id >= 0 && id < kTotal && index_of[id] >= 0 && !kParams[index_of[id]].dev; }
    std::deque<std::pair<bool, uint32_t>> owners;   // each request out: who asked (true: this plug-in), and when
    uint32_t last_flush = 0, resync_at = 0;
    bool synced = false, send_state = false;
    std::vector<int> to_ui;                      // settings moved by the host, for the editor's window
    int nrpn_msb = 0, nrpn_lsb = 0, nrpn_d = 0; bool nrpn_f = false;
    std::string status = "Looking for the FM-1's second USB MIDI port (MIDI 2)…";
    // window
    GtkWidget *plug = nullptr;
    std::unique_ptr<choc::ui::WebView> web;
    bool gui_open = false;
    static constexpr uint32_t kW = 960, kH = 640;   // the window is this size, always: the page scrolls inside it
    uint32_t gw = kW, gh = kH;
    const clap_host_timer_support_t *hts = nullptr;
    clap_id timer = 0;
    const clap_host_params_t *hp = nullptr;

    Kharayo(const clap_host_t *h);
    void request_flush() { if (hp) hp->request_flush(host); }

    // ---- the device
    void ask_own(const std::vector<uint8_t> &f) { owners.push_back({true, now_ms()}); link.send(f.data(), f.size()); }
    void get_all() {
        for (int first = 0; first < kTotal; first += 128) {
            std::vector<uint8_t> f = {0xF0, 0x7D, 0x41, 3};
            put2(f, first); put2(f, std::min(128, kTotal - first)); f.push_back(0xF7);
            ask_own(f);
        }
    }
    void send_all() {                            // the values of the state loaded: to the device
        for (int k = 0; k < kNP; k++) if (!kParams[k].dev) { pending_set[kParams[k].i] = val[kParams[k].i]; pending_src[kParams[k].i] = "project state"; }
    }
    void flush_sets() {
        if (pending_set.empty() || !link.connected()) return;
        auto it = pending_set.begin();
        while (it != pending_set.end()) {
            std::vector<uint8_t> f = {0xF0, 0x7D, 0x41, 4};
            int n = 0; std::vector<uint8_t> body;
            for (; it != pending_set.end() && n < 64; ++it, ++n) { put2(body, it->first); put3(body, it->second); dbg("SET %d %s = %d (%s)", it->first, pname(it->first), it->second, pending_src.count(it->first) ? pending_src[it->first] : "host"); }
            put2(f, n); f.insert(f.end(), body.begin(), body.end()); f.push_back(0xF7);
            ask_own(f);
        }
        pending_set.clear(); pending_src.clear();
    }
    void set_from_device(int i, int v, uint8_t flag) {   // a setting changed on the FM-1 (panel, editor, a read)
        if (i < 0 || i >= kTotal || index_of[i] < 0 || val[i] == v) return;
        val[i] = v;
        if (kParams[index_of[i]].dev) return;            // (kept, for the control channel; the host does not see it)
        out_val[i] = v; out_flag[i] = flag; any_out = true;
        request_flush();
    }
    void inbound(std::vector<uint8_t> &m) {
        if (m.size() == 2 && m[0] == 0xFF) {
            if (m[1]) { owners.clear(); synced = false; status = "FM-1 found."; std::vector<uint8_t> h = {0xF0, 0x7D, 0x41, 1, 0xF7}; ask_own(h); }
            else { status = "FM-1 not connected."; owners.clear(); }
            return;
        }
        bool for_us = false;
        if (m[0] == 0xF0 && ours(m)) {
            for (uint32_t t = now_ms(); !owners.empty() && t - owners.front().second > 2500; ) owners.pop_front();   // an answer that never came
            if (!owners.empty()) { for_us = owners.front().first; owners.pop_front(); }
            if (for_us) { own_answer(m); return; }
        } else if ((m[0] & 0xF0) == 0xB0 && m.size() >= 3) echo(m);
        else if ((m[0] & 0xF0) == 0xC0) resync_at = now_ms() + 300;       // the panel chose a piece: every setting is new
        if (gui_open && web) {
            std::string js = "window.khRecv&&khRecv([";
            for (size_t k = 0; k < m.size(); k++) js += (k ? "," : "") + std::to_string(m[k]);
            web->evaluateJavascript(js + "])");
        }
    }
    void own_answer(const std::vector<uint8_t> &f) {
        const uint8_t *b = f.data() + 4; int c = f[3];
        if (c == 1 && f.size() >= 11) {
            int n = get2(b + 1);
            if (n != kTotal || b[0] != kTableVersion) { status = "This firmware's settings (" + std::to_string(n) + ") are not the plug-in's (" + std::to_string(kTotal) + "): update one."; return; }
            if (send_state) { send_state = false; send_all(); status = "Connected: the project's settings sent."; } else get_all();
            synced = true;
        } else if (c == 3 && f.size() >= 9) {
            int first = get2(b), n = get2(b + 2);
            for (int k = 0; k < n && 4 + 3 * k + 3 <= (int)f.size() - 5; k++) set_from_device(first + k, get3(b + 4 + 3 * k), 1);
            status = "Connected.";
        }
    }
    void echo(const std::vector<uint8_t> &m) {   // the panel's changes: a setting's CC, or NRPN (the control channel)
        int ctl = 0;
        for (int k = 0; k < kNP; k++) if (!strcmp(kParams[k].name, "Ctl chan")) ctl = val[kParams[k].i];
        if ((m[0] & 15) + 1 != (ctl ? ctl : 16)) return;
        int n = m[1], v = m[2];
        for (int k = 0; k < kNP; k++) if (kParams[k].cc == n && n != 127) { set_from_device(kParams[k].i, kParams[k].lo + (int)std::lround(v * (kParams[k].hi - kParams[k].lo) / 127.0), 1); return; }
        if (n == 99) nrpn_msb = v; else if (n == 98) nrpn_lsb = v;
        else if (n == 6) { nrpn_d = v << 7; nrpn_f = true; }
        else if (n == 38 && nrpn_f) { int i = (nrpn_msb << 7) | nrpn_lsb; if (i < kTotal && index_of[i] >= 0) set_from_device(i, kParams[index_of[i]].lo + (nrpn_d | v), 1); }
    }
    // a frame the editor sends: passed on; a SET of its own is learnt (the host's knobs follow), a command that changes many settings is read back
    void from_editor(std::vector<uint8_t> &f) {
        if (f.empty()) return;
        if (getenv("KHARAYO_DEBUG")) fprintf(stderr, "kharayo: editor sends %zu bytes, cmd %d\n", f.size(), f.size() > 3 ? f[3] : -1);
        if (f[0] == 0xF0) {
            if (!ours(f)) return;
            owners.push_back({false, now_ms()});
            if (f[3] == 4 && f.size() >= 7) {
                int n = get2(f.data() + 4);
                for (int k = 0; k < n && 6 + 5 * k + 5 < (int)f.size(); k++) { int i = get2(f.data() + 6 + 5 * k), v = get3(f.data() + 8 + 5 * k); dbg("SET %d %s = %d (the editor)", i, pname(i), v); set_from_device(i, v, 2); }
            } else if (f[3] == 6 || f[3] == 8) resync_at = now_ms() + 400;
        }
        else if ((f[0] & 0xF0) == 0xC0) resync_at = now_ms() + 400;       // the editor chose a piece
        link.send(f.data(), f.size());
    }
    void tick() {
        // host automation
        uint32_t h = rh.load(std::memory_order_acquire), t = rt.load(std::memory_order_relaxed);
        while (t != h) {
            Ev e = ring[t % 1024]; t++;
            pending_set[e.id] = e.v; to_ui.push_back(e.id);        // (the value itself was set where the event came in)
        }
        rt.store(t, std::memory_order_release);
        std::vector<uint8_t> m;
        while (link.pop(m)) inbound(m);
        uint32_t n = now_ms();
        if (n - last_flush >= 10) { last_flush = n; flush_sets(); }
        if (resync_at && n >= resync_at) { resync_at = 0; get_all(); }
        if (gui_open && web && !to_ui.empty()) {
            std::string js = "window.khSet&&khSet([";
            for (size_t k = 0; k < to_ui.size(); k++) js += (k ? "," : "") + std::string("[") + std::to_string(to_ui[k]) + "," + std::to_string(val[to_ui[k]].load()) + "]";
            web->evaluateJavascript(js + "])");
            to_ui.clear();
        }
        if (gui_open) while (g_main_context_pending(nullptr)) g_main_context_iteration(nullptr, FALSE);
    }

    // ---- the window
    bool gui_create() {
        setenv("GDK_BACKEND", "x11", 1);          // (before GTK starts: the host's window is X11)
        if (getenv("KHARAYO_DEBUG")) fprintf(stderr, "kharayo: GDK_BACKEND=%s display=%s\n", getenv("GDK_BACKEND"), gdk_display_get_default() ? G_OBJECT_TYPE_NAME(gdk_display_get_default()) : "none");
        if (!gtk_init_check(nullptr, nullptr)) { if (getenv("KHARAYO_DEBUG")) fprintf(stderr, "kharayo: GTK did not start (no X display?)\n"); return false; }
        {   // CLAP's X11 sizes are physical pixels, GTK's are logical: on a scaled desktop (Xft.dpi 192: scale 2) the page's 960x640 is 1920x1280 of the host's window
            GdkDisplay *dd = gdk_display_get_default(); GdkMonitor *mon = dd ? (gdk_display_get_primary_monitor(dd) ? gdk_display_get_primary_monitor(dd) : gdk_display_get_monitor(dd, 0)) : nullptr;
            int sc = mon ? gdk_monitor_get_scale_factor(mon) : 1; if (sc < 1) sc = 1;
            gw = kW * (uint32_t)sc; gh = kH * (uint32_t)sc;
            if (getenv("KHARAYO_DEBUG")) fprintf(stderr, "kharayo: scale %d, window %ux%u\n", sc, gw, gh);
        }
        setenv("WEBKIT_DISABLE_COMPOSITING_MODE", "1", 0);
        setenv("WEBKIT_DISABLE_DMABUF_RENDERER", "1", 0);
        choc::ui::WebView::Options o;
        o.customSchemeURI = getenv("KHARAYO_PAGE") ? std::string("kharayo://editor/index.html") + getenv("KHARAYO_PAGE") : "kharayo://editor";   // (KHARAYO_PAGE="?sim&layer=pad": a test's page)
        o.fetchResource = [](const std::string &path) -> std::optional<choc::ui::WebView::Options::Resource> {
            std::string n = path == "/" || path.empty() ? "index.html" : path.substr(path[0] == '/' ? 1 : 0);
            for (const Asset *a = kAssets; a->name; a++) if (n == a->name) {
                std::string mt = n.size() > 3 && n.substr(n.size() - 3) == ".js" ? "text/javascript" : n.find(".css") != std::string::npos ? "text/css"
                               : n.find(".json") != std::string::npos ? "application/json" : "text/html";
                return choc::ui::WebView::Options::Resource(std::string_view((const char *)a->data, a->size), mt);
            }
            return std::nullopt;
        };
        web = std::make_unique<choc::ui::WebView>(o);
        if (!web->loadedOK()) { if (getenv("KHARAYO_DEBUG")) fprintf(stderr, "kharayo: the web view did not start\n"); web.reset(); return false; }
        web->bind("khSend", [this](const choc::value::ValueView &args) -> choc::value::Value {
            std::vector<uint8_t> f;
            if (args.size() >= 1 && args[0].isArray()) for (uint32_t k = 0; k < args[0].size(); k++) f.push_back((uint8_t)args[0][k].getWithDefault<int64_t>(0));
            from_editor(f);
            return {};
        });
        return true;
    }
    bool gui_parent(unsigned long xid) {
        if (!web) return false;
        plug = gtk_plug_new(xid);
        gtk_window_set_resizable(GTK_WINDOW(plug), FALSE);
        gtk_widget_set_size_request(GTK_WIDGET(web->getViewHandle()), (int)kW, (int)kH);
        gtk_window_set_default_size(GTK_WINDOW(plug), (int)kW, (int)kH);
        gtk_container_add(GTK_CONTAINER(plug), GTK_WIDGET(web->getViewHandle()));
        gtk_widget_show_all(plug);
        return true;
    }
    void gui_destroy() {
        gui_open = false;
        if (web && plug) gtk_container_remove(GTK_CONTAINER(plug), GTK_WIDGET(web->getViewHandle()));
        if (plug) { gtk_widget_destroy(plug); plug = nullptr; }
        web.reset();
    }
};

static Kharayo *A(const clap_plugin_t *p) { return (Kharayo *)p->plugin_data; }

// ---- params
static uint32_t p_count(const clap_plugin_t *pl) { return (uint32_t)A(pl)->listed.size() + 1; }
static bool p_info(const clap_plugin_t *pl, uint32_t k, clap_param_info_t *o) {
    memset(o, 0, sizeof *o);
    if (k == (uint32_t)A(pl)->listed.size()) {
        o->id = kSendParam; o->flags = CLAP_PARAM_IS_STEPPED; o->min_value = 0; o->max_value = 1; o->default_value = 0;
        snprintf(o->name, sizeof o->name, "Send to FM-1 on open"); snprintf(o->module, sizeof o->module, "Plug-in"); return true;
    }
    if (k >= A(pl)->listed.size()) return false;
    const PInfo &p = kParams[A(pl)->listed[k]];
    o->id = p.i; o->flags = CLAP_PARAM_IS_AUTOMATABLE | CLAP_PARAM_IS_STEPPED;
    o->min_value = p.lo; o->max_value = p.hi; o->default_value = p.def;
    snprintf(o->name, sizeof o->name, "%s · %s", p.group, p.name); snprintf(o->module, sizeof o->module, "%s", p.group);
    (void)pl; return true;
}
static bool p_value(const clap_plugin_t *pl, clap_id id, double *v) {
    Kharayo *a = A(pl);
    if (id == kSendParam) { *v = a->send_on_open; return true; }
    if (!a->host_sees((int)id)) return false;
    *v = a->val[id]; return true;
}
static bool p_text(const clap_plugin_t *, clap_id, double v, char *o, uint32_t n) { snprintf(o, n, "%d", (int)std::lround(v)); return true; }
static bool p_parse(const clap_plugin_t *, clap_id, const char *s, double *v) { *v = atof(s); return true; }
static void handle_in(Kharayo *a, const clap_event_header_t *h) {
    if (h->space_id != CLAP_CORE_EVENT_SPACE_ID || h->type != CLAP_EVENT_PARAM_VALUE) return;
    const clap_event_param_value_t *e = (const clap_event_param_value_t *)h;
    int v = (int)std::lround(e->value);
    if ((int)e->param_id != (int)kSendParam && !a->host_sees((int)e->param_id)) return;
    if ((int)e->param_id == (int)kSendParam) { a->send_on_open = v; return; }
    if (a->val[e->param_id] == v) return;
    a->val[e->param_id] = v;
    uint32_t w = a->rh.load(std::memory_order_relaxed);
    if (w - a->rt.load(std::memory_order_acquire) >= 1024) return;
    a->ring[w % 1024] = {(int)e->param_id, v};
    a->rh.store(w + 1, std::memory_order_release);
}
static void emit(Kharayo *a, const clap_output_events_t *out) {
    if (!a->any_out.exchange(false)) return;
    for (int k = 0; k < kNP; k++) {
        int i = kParams[k].i;
        if (kParams[k].dev) continue;
        uint8_t f = a->out_flag[i].exchange(0);
        if (!f) continue;
        clap_event_param_gesture_t g = {{sizeof g, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_GESTURE_BEGIN, 0}, (clap_id)i};
        if (f == 2) out->try_push(out, &g.header);
        clap_event_param_value_t e = {{sizeof e, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0}, (clap_id)i, nullptr, -1, -1, -1, -1, (double)a->out_val[i].load()};
        out->try_push(out, &e.header);
        if (f == 2) { g.header.type = CLAP_EVENT_PARAM_GESTURE_END; out->try_push(out, &g.header); }
    }
}
static void p_flush(const clap_plugin_t *pl, const clap_input_events_t *in, const clap_output_events_t *out) {
    Kharayo *a = A(pl);
    for (uint32_t k = 0; k < in->size(in); k++) handle_in(a, in->get(in, k));
    emit(a, out);
}
static const clap_plugin_params_t kParamsExt = {p_count, p_info, p_value, p_text, p_parse, p_flush};

// ---- state: "KHRY", the send flag, then every setting
static bool s_save(const clap_plugin_t *pl, const clap_ostream_t *os) {
    Kharayo *a = A(pl);
    std::vector<int32_t> d; d.push_back(0x5952484B); d.push_back(a->send_on_open); d.push_back(kTotal);
    for (int i = 0; i < kTotal; i++) d.push_back(a->val[i]);
    const char *p = (const char *)d.data(); size_t left = d.size() * 4;
    while (left) { int64_t n = os->write(os, p, left); if (n <= 0) return false; p += n; left -= (size_t)n; }
    return true;
}
static bool s_load(const clap_plugin_t *pl, const clap_istream_t *is) {
    Kharayo *a = A(pl);
    // A state saved by another build holds another number of settings (they are only ever appended): keep the ones
    // both have, leave the new ones as they are, drop the extra.
    int32_t h[3];
    char *q = (char *)h; size_t left = sizeof h;
    while (left) { int64_t n = is->read(is, q, left); if (n <= 0) return false; q += n; left -= (size_t)n; }
    if (h[0] != 0x5952484B || h[2] < 0 || h[2] > 4096) return false;
    std::vector<int32_t> d((size_t)h[2]);
    q = (char *)d.data(); left = d.size() * 4;
    while (left) { int64_t n = is->read(is, q, left); if (n <= 0) return false; q += n; left -= (size_t)n; }
    a->send_on_open = h[1];
    for (int i = 0; i < kTotal && i < h[2]; i++) if (a->host_sees(i)) a->val[i] = d[(size_t)i];   // (not the FM-1's own setup: its USB audio would make it leave the bus)
    a->send_state = h[1] != 0;
    if (a->hp) a->hp->rescan(a->host, CLAP_PARAM_RESCAN_VALUES);
    return true;
}
static const clap_plugin_state_t kStateExt = {s_save, s_load};

// ---- notes pass through
static uint32_t np_count(const clap_plugin_t *, bool) { return 1; }
static bool np_get(const clap_plugin_t *, uint32_t k, bool, clap_note_port_info_t *i) {
    if (k) return false;
    i->id = 0; i->supported_dialects = CLAP_NOTE_DIALECT_CLAP | CLAP_NOTE_DIALECT_MIDI; i->preferred_dialect = CLAP_NOTE_DIALECT_CLAP;
    snprintf(i->name, sizeof i->name, "Notes"); return true;
}
static const clap_plugin_note_ports_t kNotePorts = {np_count, np_get};

// ---- timer
static void t_fire(const clap_plugin_t *pl, clap_id) { A(pl)->tick(); }
static const clap_plugin_timer_support_t kTimerExt = {t_fire};

// ---- gui
static bool g_api(const clap_plugin_t *, const char *api, bool floating) { return !floating && !strcmp(api, CLAP_WINDOW_API_X11); }
static bool g_pref(const clap_plugin_t *, const char **api, bool *floating) { *api = CLAP_WINDOW_API_X11; *floating = false; return true; }
static bool g_create(const clap_plugin_t *pl, const char *, bool) { return A(pl)->gui_create(); }
static void g_destroy(const clap_plugin_t *pl) { A(pl)->gui_destroy(); }
static bool g_scale(const clap_plugin_t *, double) { return false; }          // (the window works its own scale out: gui_create)
static bool g_size(const clap_plugin_t *pl, uint32_t *w, uint32_t *h) { *w = A(pl)->gw; *h = A(pl)->gh; return true; }
static bool g_can(const clap_plugin_t *) { return false; }
static bool g_hints(const clap_plugin_t *, clap_gui_resize_hints_t *h) { h->can_resize_horizontally = h->can_resize_vertically = false; h->preserve_aspect_ratio = false; h->aspect_ratio_width = h->aspect_ratio_height = 1; return true; }
static bool g_adjust(const clap_plugin_t *pl, uint32_t *w, uint32_t *h) { *w = A(pl)->gw; *h = A(pl)->gh; return true; }
static bool g_set_size(const clap_plugin_t *pl, uint32_t w, uint32_t h) {
    return w == A(pl)->gw && h == A(pl)->gh;             // not resizable
}
static bool g_parent(const clap_plugin_t *pl, const clap_window_t *w) { return !strcmp(w->api, CLAP_WINDOW_API_X11) && A(pl)->gui_parent(w->x11); }
static bool g_transient(const clap_plugin_t *, const clap_window_t *) { return false; }
static void g_title(const clap_plugin_t *, const char *) {}
static bool g_show(const clap_plugin_t *pl) { Kharayo *a = A(pl); a->gui_open = true; if (a->plug) gtk_widget_show_all(a->plug); return true; }
static bool g_hide(const clap_plugin_t *pl) { A(pl)->gui_open = false; return true; }
static const clap_plugin_gui_t kGui = {g_api, g_pref, g_create, g_destroy, g_scale, g_size, g_can, g_hints, g_adjust, g_set_size, g_parent, g_transient, g_title, g_show, g_hide};

// ---- the plug-in
static bool pl_init(const clap_plugin_t *pl) {
    Kharayo *a = A(pl);
    a->hp = (const clap_host_params_t *)a->host->get_extension(a->host, CLAP_EXT_PARAMS);
    a->hts = (const clap_host_timer_support_t *)a->host->get_extension(a->host, CLAP_EXT_TIMER_SUPPORT);
    if (a->hts) a->hts->register_timer(a->host, 15, &a->timer);
    if (!a->link.owner()) a->status = "Another KHARAYO plug-in has the FM-1's port (or its second USB MIDI port can't be opened).";
    return true;
}
static void pl_destroy(const clap_plugin_t *pl) {
    Kharayo *a = A(pl);
    if (a->hts && a->timer) a->hts->unregister_timer(a->host, a->timer);
    a->gui_destroy();
    delete a;
}
static bool pl_activate(const clap_plugin_t *, double, uint32_t, uint32_t) { return true; }
static void pl_deactivate(const clap_plugin_t *) {}
static bool pl_start(const clap_plugin_t *) { return true; }
static void pl_stop(const clap_plugin_t *) {}
static void pl_reset(const clap_plugin_t *) {}
static clap_process_status pl_process(const clap_plugin_t *pl, const clap_process_t *p) {
    Kharayo *a = A(pl);
    const clap_input_events_t *in = p->in_events;
    for (uint32_t k = 0; k < in->size(in); k++) {
        const clap_event_header_t *h = in->get(in, k);
        if (h->space_id == CLAP_CORE_EVENT_SPACE_ID && h->type == CLAP_EVENT_PARAM_VALUE) handle_in(a, h);
        else if (h->space_id == CLAP_CORE_EVENT_SPACE_ID && (h->type <= CLAP_EVENT_NOTE_EXPRESSION || h->type == CLAP_EVENT_MIDI || h->type == CLAP_EVENT_MIDI_SYSEX || h->type == CLAP_EVENT_MIDI2)) p->out_events->try_push(p->out_events, h);   // notes go through
    }
    emit(a, p->out_events);
    return CLAP_PROCESS_CONTINUE;
}
static const void *pl_ext(const clap_plugin_t *, const char *id) {
    if (!strcmp(id, CLAP_EXT_PARAMS)) return &kParamsExt;
    if (!strcmp(id, CLAP_EXT_STATE)) return &kStateExt;
    if (!strcmp(id, CLAP_EXT_NOTE_PORTS)) return &kNotePorts;
    if (!strcmp(id, CLAP_EXT_TIMER_SUPPORT)) return &kTimerExt;
    if (!strcmp(id, CLAP_EXT_GUI)) return &kGui;
    return nullptr;
}
static void pl_tick(const clap_plugin_t *) {}

Kharayo::Kharayo(const clap_host_t *h) : host(h) {
    for (int i = 0; i <= kTotal; i++) index_of[i] = -1;
    for (int i = 0; i < kTotal; i++) { val[i] = 0; out_val[i] = 0; out_flag[i] = 0; }
    for (int k = 0; k < kNP; k++) { index_of[kParams[k].i] = k; val[kParams[k].i] = kParams[k].def; if (!kParams[k].dev) listed.push_back(k); }
    plugin = {&kDesc, this, pl_init, pl_destroy, pl_activate, pl_deactivate, pl_start, pl_stop, pl_reset, pl_process, pl_ext, pl_tick};
}

// ---- the factory
static uint32_t f_count(const clap_plugin_factory_t *) { return 1; }
static const clap_plugin_descriptor_t *f_desc(const clap_plugin_factory_t *, uint32_t k) { return k ? nullptr : &kDesc; }
static const clap_plugin_t *f_create(const clap_plugin_factory_t *, const clap_host_t *host, const char *id) {
    if (strcmp(id, kDesc.id)) return nullptr;
    return &(new Kharayo(host))->plugin;
}
static const clap_plugin_factory_t kFactory = {f_count, f_desc, f_create};
static bool e_init(const char *) { return true; }
static void e_deinit() {}
static const void *e_get(const char *id) { return !strcmp(id, CLAP_PLUGIN_FACTORY_ID) ? &kFactory : nullptr; }
extern "C" CLAP_EXPORT const clap_plugin_entry_t clap_entry = {CLAP_VERSION, e_init, e_deinit, e_get};
