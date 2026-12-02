// SPDX-License-Identifier: MPL-2.0
// A small CLAP host: loads KHARAYO.clap, checks its parameters and state, runs a process call with automation, and with --gui
// opens its window on an X window of its own for a few seconds (the editor's page must call the plug-in: KHARAYO_DEBUG=1 shows it).
// usage: host_smoke KHARAYO.clap [--gui]
#include <clap/clap.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <vector>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s (line %d)\n", #c, __LINE__); fails++; } else printf("  ok %s\n", #c); } while (0)

static const clap_host_t *gh;
static const clap_plugin_t *gpl;
static const clap_plugin_timer_support_t *gts;
static clap_id next_timer = 1; static uint32_t timer_ms = 0; static clap_id timer_id = 0;
static const void *host_ext(const clap_host_t *, const char *id) {
    static clap_host_timer_support_t ts = {[](const clap_host_t *, uint32_t ms, clap_id *i) { timer_ms = ms; timer_id = next_timer++; *i = timer_id; return true; }, [](const clap_host_t *, clap_id) { return true; }};
    static clap_host_params_t ps = {[](const clap_host_t *, clap_param_rescan_flags) {}, [](const clap_host_t *, clap_id, clap_param_clear_flags) {}, [](const clap_host_t *) {}};
    if (!strcmp(id, CLAP_EXT_TIMER_SUPPORT)) return &ts;
    if (!strcmp(id, CLAP_EXT_PARAMS)) return &ps;
    return nullptr;
}
struct Buf { std::vector<char> d; size_t r = 0; };

int main(int argc, char **argv) {
    void *so = dlopen(argv[1], RTLD_NOW);
    if (!so) { printf("%s\n", dlerror()); return 1; }
    auto *entry = (const clap_plugin_entry_t *)dlsym(so, "clap_entry");
    CHECK(entry && entry->init(argv[1]));
    auto *fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    CHECK(fac && fac->get_plugin_count(fac) == 1);
    static clap_host_t host = {CLAP_VERSION, nullptr, "smoke", "x", "", "0", host_ext, [](const clap_host_t *) {}, [](const clap_host_t *) {}, [](const clap_host_t *) {}};
    auto *pl = fac->create_plugin(fac, &host, "dev.ancodia.kharayo");
    CHECK(pl && pl->init(pl)); gpl = pl;
    CHECK(timer_ms == 15);
    auto *pp = (const clap_plugin_params_t *)pl->get_extension(pl, CLAP_EXT_PARAMS);
    uint32_t n = pp->count(pl);
    printf("  %u parameters\n", n);
    CHECK(n > 250);
    clap_param_info_t inf; bool all = true; double v;
    for (uint32_t k = 0; k < n; k++) { if (!pp->get_info(pl, k, &inf) || !pp->get_value(pl, inf.id, &v) || v < inf.min_value || v > inf.max_value) all = false; }
    CHECK(all);
    {   // the FM-1's own setup (the Global group) is not the host's: its USB audio setting would make the FM-1 leave the USB bus
        bool listed = false; double dv;
        for (uint32_t k = 0; k < n; k++) { pp->get_info(pl, k, &inf); if (inf.id == 16 || inf.id == 262 || inf.id == 272 || inf.id == 326) listed = true; }   // Tune, Audio out, USB audio, Backdrop
        CHECK(!listed);
        CHECK(!pp->get_value(pl, 272, &dv));
        printf("  ok the FM-1's setup is not a parameter (%u listed)\n", n);
    }
    pp->get_info(pl, 0, &inf); printf("  first: %s / %s id %u (%g..%g, %g)\n", inf.module, inf.name, inf.id, inf.min_value, inf.max_value, inf.default_value);
    CHECK(pl->activate(pl, 44100, 16, 256) && pl->start_processing(pl));
    // automation: set parameter 0 to 77 through process()
    struct In { clap_input_events_t e; clap_event_param_value_t ev; } in;
    in.ev = {{sizeof in.ev, 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0}, inf.id, nullptr, -1, -1, -1, -1, 77};
    in.e.ctx = &in; in.e.size = [](const clap_input_events_t *) { return 1u; };
    in.e.get = [](const clap_input_events_t *l, uint32_t) -> const clap_event_header_t * { return &((In *)l->ctx)->ev.header; };
    clap_output_events_t out = {nullptr, [](const clap_output_events_t *, const clap_event_header_t *) { return true; }};
    clap_process_t pr = {};
    pr.frames_count = 256; pr.in_events = &in.e; pr.out_events = &out;
    CHECK(pl->process(pl, &pr) == CLAP_PROCESS_CONTINUE);
    auto *pt = (const clap_plugin_timer_support_t *)pl->get_extension(pl, CLAP_EXT_TIMER_SUPPORT);
    pt->on_timer(pl, timer_id);
    pp->get_value(pl, inf.id, &v); CHECK(v == 77);
    // state round trip
    auto *st = (const clap_plugin_state_t *)pl->get_extension(pl, CLAP_EXT_STATE);
    Buf b; clap_ostream_t os = {&b, [](const clap_ostream_t *s, const void *p, uint64_t n) { auto *x = (Buf *)s->ctx; x->d.insert(x->d.end(), (const char *)p, (const char *)p + n); return (int64_t)n; }};
    CHECK(st->save(pl, &os) && b.d.size() > 1000);
    clap_istream_t is = {&b, [](const clap_istream_t *s, void *p, uint64_t n) { auto *x = (Buf *)s->ctx; size_t k = std::min<size_t>(n, x->d.size() - x->r); memcpy(p, x->d.data() + x->r, k); x->r += k; return (int64_t)k; }};
    CHECK(st->load(pl, &is));
    pp->get_value(pl, inf.id, &v); CHECK(v == 77);
    // a state of an older build (fewer settings) and of a newer one (more) still loads; the first settings are kept
    for (int cnt : {278, 300}) {
        std::vector<int32_t> w = {0x31424D41, 0, cnt};
        for (int i = 0; i < cnt; i++) w.push_back(i == 0 ? 55 : 0);
        Buf o; o.d.assign((char *)w.data(), (char *)w.data() + w.size() * 4);
        clap_istream_t is2 = {&o, is.read};
        CHECK(st->load(pl, &is2));
        pp->get_value(pl, inf.id, &v); CHECK(v == 55);
    }
    {   // a short or foreign one does not
        std::vector<int32_t> w = {0x12345678, 0, 4};
        Buf o; o.d.assign((char *)w.data(), (char *)w.data() + w.size() * 4);
        clap_istream_t is3 = {&o, is.read};
        CHECK(!st->load(pl, &is3));
    }
    if (argc > 2 && !strcmp(argv[2], "--gui")) {
        Display *d = XOpenDisplay(nullptr);
        CHECK(d != nullptr);
        auto *g = (const clap_plugin_gui_t *)pl->get_extension(pl, CLAP_EXT_GUI);
        CHECK(g->is_api_supported(pl, CLAP_WINDOW_API_X11, false));
        CHECK(g->create(pl, CLAP_WINDOW_API_X11, false));
        uint32_t gw = 0, gh = 0;                         // the size the plug-in asks for (physical pixels: 960x640 times the desktop's scale)
        CHECK(g->get_size(pl, &gw, &gh));
        Window w = XCreateSimpleWindow(d, DefaultRootWindow(d), 0, 0, gw, gh, 0, 0, 0xffffff);
        XMapWindow(d, w); XFlush(d);
        printf("  window %lu %ux%u\n", (unsigned long)w, gw, gh); fflush(stdout);
        clap_window_t cw; cw.api = CLAP_WINDOW_API_X11; cw.x11 = (clap_xwnd)w;
        CHECK(g->set_parent(pl, &cw));
        CHECK(g->show(pl));
        for (int k = 0; k < (getenv("KHARAYO_SECS") ? atoi(getenv("KHARAYO_SECS")) * 66 : 400); k++) { pt->on_timer(pl, timer_id); while (XPending(d)) { XEvent e; XNextEvent(d, &e); } usleep(15000); }   // 6 s
        {   // the plug's window fills the host's
            Window root, par, *kids = nullptr; unsigned nk = 0; bool fill = false;
            if (XQueryTree(d, w, &root, &par, &kids, &nk)) { for (unsigned k = 0; k < nk; k++) { XWindowAttributes at; if (XGetWindowAttributes(d, kids[k], &at) && at.width == (int)gw && at.height == (int)gh) fill = true; } if (kids) XFree(kids); }
            CHECK(fill); if (fill) printf("  ok plug fills the window %ux%u\n", gw, gh);
        }
        if (getenv("KHARAYO_XSHOT")) {                      // the window's picture, as a PPM (for a check of the layout)
            XImage *im = XGetImage(d, w, 0, 0, gw, gh, AllPlanes, ZPixmap);
            if (im) { FILE *f = fopen(getenv("KHARAYO_XSHOT"), "wb"); fprintf(f, "P6\n%u %u\n255\n", gw, gh);
                for (uint32_t y = 0; y < gh; y++) for (uint32_t x = 0; x < gw; x++) { unsigned long px = XGetPixel(im, x, y); fputc((px >> 16) & 255, f); fputc((px >> 8) & 255, f); fputc(px & 255, f); }
                fclose(f); XDestroyImage(im); }
        }
        g->hide(pl); g->destroy(pl);
        XDestroyWindow(d, w); XCloseDisplay(d);
    }
    pl->stop_processing(pl); pl->deactivate(pl); pl->destroy(pl);
    entry->deinit();
    printf(fails ? "FAILED\n" : "all ok\n");
    return fails != 0;
}
