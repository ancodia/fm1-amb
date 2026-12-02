// SPDX-License-Identifier: MPL-2.0
// The plug-in's line to the FM-1: its second USB MIDI port ("MIDI 2", the editor's: a DAW holds the first), over ALSA sequencer.
// One plug-in at a time has it (a lock file); the others say so. Messages in come on a queue for the main thread.
#pragma once
#include <cstdint>
#include <memory>
#include <vector>

class Link {
public:
    Link();
    ~Link();
    bool owner() const;                       // this instance holds the line (no other KHARAYO plug-in has it)
    bool connected() const;                   // the FM-1's port is there and subscribed
    void send(const uint8_t *p, size_t n);    // a SysEx frame (F0..F7), a control change or a program change. Any thread
    bool pop(std::vector<uint8_t> &m);        // the next message from the FM-1: a SysEx frame, or a 3-byte control change.
                                              // {0xFF, 1} / {0xFF, 0}: the FM-1 came / went. Main thread
private:
    struct Impl;
    std::unique_ptr<Impl> p;
};
