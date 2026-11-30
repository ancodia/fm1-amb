// SPDX-License-Identifier: MPL-2.0
// Undo and redo. A step is what some settings were before a change: [index -> value]. Changes made close together (one drag of a
// slider) are one step; a command the device runs is pushed whole. Undoing returns what to put back, and keeps its inverse for redo.
export class History {
  constructor(max = 200, groupMs = 600) { this.max = max; this.groupMs = groupMs; this.clear(); }
  clear() { this.undos = []; this.redos = []; this.at = -Infinity; this.open = false; }
  get canUndo() { return this.undos.length > 0; }
  get canRedo() { return this.redos.length > 0; }
  // setting i is about to change from `old`; `now`: the time in ms
  note(i, old, now) {
    if (this.open && now - this.at < this.groupMs) { const top = this.undos[this.undos.length - 1]; if (!top.has(i)) top.set(i, old); }
    else { this.undos.push(new Map([[i, old]])); if (this.undos.length > this.max) this.undos.shift(); this.open = true; }
    this.at = now; this.redos = [];
  }
  push(was) { if (!was.size) return; this.undos.push(was); if (this.undos.length > this.max) this.undos.shift(); this.redos = []; this.open = false; }
  // `current(i)`: a setting's value now. -> the settings to put back, or null
  undo(current) { return this.take(this.undos, this.redos, current); }
  redo(current) { return this.take(this.redos, this.undos, current); }
  take(from, to, current) {
    const was = from.pop(); if (!was) return null;
    to.push(new Map([...was.keys()].map((i) => [i, current(i)]))); this.open = false;
    return was;
  }
}
