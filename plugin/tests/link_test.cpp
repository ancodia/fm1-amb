// SPDX-License-Identifier: MPL-2.0
// The plug-in's line against a stand-in FM-1 (an ALSA client with the two ports): found by name, SysEx both ways, a control change in.
#include "link.h"
#include <alsa/asoundlib.h>
#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s (line %d)\n", #c, __LINE__); fails++; } else printf("  ok %s\n", #c); } while (0)
int main() {
    snd_seq_t *s; snd_seq_open(&s, "default", SND_SEQ_OPEN_DUPLEX, 0);
    snd_seq_set_client_name(s, "KHARAYO FM-1");
    int p1 = snd_seq_create_simple_port(s, "KHARAYO FM-1 MIDI 1", SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_READ | SND_SEQ_PORT_CAP_SUBS_WRITE, SND_SEQ_PORT_TYPE_MIDI_GENERIC);
    int p2 = snd_seq_create_simple_port(s, "KHARAYO FM-1 MIDI 2", SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_READ | SND_SEQ_PORT_CAP_SUBS_WRITE, SND_SEQ_PORT_TYPE_MIDI_GENERIC);
    (void)p1;
    Link a;
    CHECK(a.owner());
    Link b;
    CHECK(!b.owner());                                    // a second one finds the lock taken
    std::vector<uint8_t> m;
    bool came = false;
    for (int k = 0; k < 80 && !came; k++) { if (a.pop(m) && m.size() == 2 && m[0] == 0xFF && m[1] == 1) came = true; std::this_thread::sleep_for(std::chrono::milliseconds(50)); }
    CHECK(came && a.connected());
    // the plug-in sends HELLO: it arrives on the second port only
    const uint8_t hello[] = {0xF0, 0x7D, 0x41, 1, 0xF7};
    a.send(hello, sizeof hello);
    snd_seq_event_t *ev = nullptr; bool got = false;
    for (int k = 0; k < 40 && !got; k++) { if (snd_seq_event_input_pending(s, 1) && snd_seq_event_input(s, &ev) >= 0) { got = ev->type == SND_SEQ_EVENT_SYSEX && ev->data.ext.len == 5 && ev->dest.port == p2 && ((uint8_t *)ev->data.ext.ptr)[3] == 1; } else std::this_thread::sleep_for(std::chrono::milliseconds(25)); }
    CHECK(got);
    // the stand-in answers with a SysEx and a control change
    const uint8_t ans[] = {0xF0, 0x7D, 0x41, 1, 3, 2, 22, 0, 28, 8, 0xF7};
    snd_seq_event_t out; snd_seq_ev_clear(&out); snd_seq_ev_set_source(&out, p2); snd_seq_ev_set_subs(&out); snd_seq_ev_set_direct(&out);
    snd_seq_ev_set_sysex(&out, sizeof ans, (void *)ans); snd_seq_event_output_direct(s, &out);
    snd_seq_ev_clear(&out); snd_seq_ev_set_source(&out, p2); snd_seq_ev_set_subs(&out); snd_seq_ev_set_direct(&out);
    snd_seq_ev_set_controller(&out, 15, 7, 99); snd_seq_event_output_direct(s, &out);
    std::vector<std::vector<uint8_t>> in;
    for (int k = 0; k < 40 && in.size() < 2; k++) { if (a.pop(m)) in.push_back(m); else std::this_thread::sleep_for(std::chrono::milliseconds(25)); }
    CHECK(in.size() == 2 && in[0].size() == sizeof ans && in[0][3] == 1);
    CHECK(in.size() == 2 && in[1].size() == 3 && in[1][0] == 0xBF && in[1][1] == 7 && in[1][2] == 99);
    // the FM-1 goes: the line says so
    snd_seq_close(s);
    bool went = false;
    for (int k = 0; k < 60 && !went; k++) { if (a.pop(m) && m.size() == 2 && m[0] == 0xFF && m[1] == 0) went = true; std::this_thread::sleep_for(std::chrono::milliseconds(50)); }
    CHECK(went && !a.connected());
    printf(fails ? "FAILED\n" : "all ok\n");
    return fails != 0;
}
