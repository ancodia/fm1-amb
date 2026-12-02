// SPDX-License-Identifier: MPL-2.0
#include "link.h"
#include <alsa/asoundlib.h>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <mutex>
#include <poll.h>
#include <string>
#include <sys/file.h>
#include <thread>
#include <unistd.h>

struct Link::Impl {
    snd_seq_t *seq = nullptr;
    int port = -1, me = -1, dc = -1, dp = -1, lockfd = -1;
    bool owner = false;
    std::atomic<bool> stop{false}, conn{false};
    std::mutex outm, inm;
    std::deque<std::vector<uint8_t>> in;
    std::vector<uint8_t> sx;
    std::thread th;

    void push(std::vector<uint8_t> m) { std::lock_guard<std::mutex> g(inm); if (in.size() < 4096) in.push_back(std::move(m)); }

    bool find(int &c, int &p) {                       // the FM-1's second port: a kernel client named FM-1 / AMB, its port "MIDI 2"
        snd_seq_client_info_t *ci; snd_seq_port_info_t *pi;
        snd_seq_client_info_alloca(&ci); snd_seq_port_info_alloca(&pi);
        snd_seq_client_info_set_client(ci, -1);
        while (snd_seq_query_next_client(seq, ci) >= 0) {
            int cl = snd_seq_client_info_get_client(ci);
            const char *nm = snd_seq_client_info_get_name(ci);
            if (cl == me || cl == 0 || strcasestr(nm, "plug-in")) continue;   // (the FM-1 is a kernel client; a test's stand-in is not)
            if (!strcasestr(nm, "FM-1") && !strcasestr(nm, "AMB")) continue;
            snd_seq_port_info_set_client(pi, cl); snd_seq_port_info_set_port(pi, -1);
            while (snd_seq_query_next_port(seq, pi) >= 0) {
                const char *pn = snd_seq_port_info_get_name(pi);
                if (strcasestr(pn, "MIDI 2") || strcasestr(pn, "editor")) { c = cl; p = snd_seq_port_info_get_port(pi); return true; }
            }
        }
        return false;
    }
    void drop() { if (conn.exchange(false)) { snd_seq_disconnect_from(seq, port, dc, dp); snd_seq_disconnect_to(seq, port, dc, dp); push({0xFF, 0}); } }
    void event(snd_seq_event_t *ev) {
        switch (ev->type) {
        case SND_SEQ_EVENT_SYSEX: {
            const uint8_t *d = (const uint8_t *)ev->data.ext.ptr; unsigned n = ev->data.ext.len;
            if (n && d[0] == 0xF0) sx.clear();
            sx.insert(sx.end(), d, d + n);
            if (!sx.empty() && sx.back() == 0xF7) { push(sx); sx.clear(); }
            break; }
        case SND_SEQ_EVENT_CONTROLLER:
            push({(uint8_t)(0xB0 | (ev->data.control.channel & 15)), (uint8_t)ev->data.control.param, (uint8_t)ev->data.control.value});
            break;
        case SND_SEQ_EVENT_PGMCHANGE:
            push({(uint8_t)(0xC0 | (ev->data.control.channel & 15)), (uint8_t)ev->data.control.value});
            break;
        case SND_SEQ_EVENT_PORT_EXIT: case SND_SEQ_EVENT_CLIENT_EXIT:
            if (conn && ev->data.addr.client == dc) drop();
            break;
        default: break;
        }
    }
    void run() {
        int nfd = snd_seq_poll_descriptors_count(seq, POLLIN);
        std::vector<pollfd> fds(nfd);
        snd_seq_poll_descriptors(seq, fds.data(), nfd, POLLIN);
        int idle = 0;
        while (!stop) {
            if (!conn) {
                int c, p;
                if (idle-- <= 0 && (idle = 4, find(c, p))) {
                    if (snd_seq_connect_from(seq, port, c, p) >= 0 && snd_seq_connect_to(seq, port, c, p) >= 0) { dc = c; dp = p; conn = true; push({0xFF, 1}); }
                }
            }
            if (poll(fds.data(), nfd, 500) > 0) {
                snd_seq_event_t *ev = nullptr;
                while (snd_seq_event_input(seq, &ev) >= 0 && ev) { event(ev); snd_seq_free_event(ev); ev = nullptr; }
            }
        }
    }
};

Link::Link() : p(new Impl) {
    const char *rt = getenv("XDG_RUNTIME_DIR");
    std::string path = std::string(rt ? rt : "/tmp") + "/kharayo-link.lock";
    p->lockfd = open(path.c_str(), O_CREAT | O_RDWR, 0600);
    if (p->lockfd < 0 || flock(p->lockfd, LOCK_EX | LOCK_NB) != 0) return;     // another KHARAYO plug-in has it
    if (snd_seq_open(&p->seq, "default", SND_SEQ_OPEN_DUPLEX, SND_SEQ_NONBLOCK) < 0) { p->seq = nullptr; return; }
    snd_seq_set_client_name(p->seq, "KHARAYO plug-in");
    p->me = snd_seq_client_id(p->seq);
    p->port = snd_seq_create_simple_port(p->seq, "editor", SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_WRITE, SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    snd_seq_connect_from(p->seq, p->port, SND_SEQ_CLIENT_SYSTEM, SND_SEQ_PORT_SYSTEM_ANNOUNCE);
    p->owner = true;
    p->th = std::thread([this] { p->run(); });
}

Link::~Link() {
    p->stop = true;
    if (p->th.joinable()) p->th.join();
    if (p->seq) snd_seq_close(p->seq);
    if (p->lockfd >= 0) close(p->lockfd);
}

bool Link::owner() const { return p->owner; }
bool Link::connected() const { return p->conn; }

void Link::send(const uint8_t *d, size_t n) {
    if (!p->conn || !n) return;
    std::lock_guard<std::mutex> g(p->outm);
    snd_seq_event_t ev;
    snd_seq_ev_clear(&ev);
    snd_seq_ev_set_source(&ev, p->port);
    snd_seq_ev_set_dest(&ev, p->dc, p->dp);
    snd_seq_ev_set_direct(&ev);
    if (d[0] == 0xF0) snd_seq_ev_set_sysex(&ev, n, (void *)d);
    else if ((d[0] & 0xF0) == 0xB0 && n >= 3) snd_seq_ev_set_controller(&ev, d[0] & 15, d[1], d[2]);
    else if ((d[0] & 0xF0) == 0xC0 && n >= 2) snd_seq_ev_set_pgmchange(&ev, d[0] & 15, d[1]);
    else return;
    snd_seq_event_output_direct(p->seq, &ev);
}

bool Link::pop(std::vector<uint8_t> &m) {
    std::lock_guard<std::mutex> g(p->inm);
    if (p->in.empty()) return false;
    m = std::move(p->in.front());
    p->in.pop_front();
    return true;
}
