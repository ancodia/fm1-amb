// SPDX-License-Identifier: MPL-2.0
// The editor's icons: inline SVG, 24 x 24, drawn with the text's colour (no fonts or files to load).
const P = {
  song: '<path d="M9 18V6l10-2v12"/><circle cx="6.5" cy="18" r="2.5"/><circle cx="16.5" cy="16" r="2.5"/>',
  pad: '<path d="M2 15c2.5-7 5-7 7.500 0s5 7 7.500 0 3-5 5-5"/>',
  bells: '<path d="M6 17c0-6 1-10 6-10s6 4 6 10l1.500 2h-15z"/><path d="M12 7V4"/><path d="M10 21h4"/>',
  bass: '<path d="M3 12h3l2-7 3 14 3-10 2 3h5"/>',
  pulse: '<circle cx="12" cy="12" r="3"/><circle cx="12" cy="12" r="7" opacity=".5"/><circle cx="12" cy="12" r="10.500" opacity=".25"/>',
  space: '<path d="M3 12c0-5 4-9 9-9"/><path d="M7 12c0-2.800 2.200-5 5-5"/><circle cx="12" cy="12" r="1.600"/><path d="M12 21c5 0 9-4 9-9"/><path d="M12 17c2.800 0 5-2.200 5-5"/>',
  device: '<circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3M5 5l2 2M17 17l2 2M19 5l-2 2M7 17l-2 2"/>',
  listen: '<path d="M4 14v-2a8 8 0 0 1 16 0v2"/><rect x="3" y="14" width="4" height="6" rx="1.500"/><rect x="17" y="14" width="4" height="6" rx="1.500"/>',
  record: '<circle cx="12" cy="12" r="6"/>',
  speaker: '<path d="M4 9v6h4l5 4V5L8 9z"/><path d="M16 9c1.500 1.500 1.500 4.500 0 6M18.500 6.500c3 3 3 8 0 11"/>',
  muted: '<path d="M4 9v6h4l5 4V5L8 9z"/><path d="M17 9l5 6M22 9l-5 6"/>',
  solo: '<circle cx="12" cy="12" r="9"/><path d="M15 9c-1-1.200-5-1.500-5 0.800s5 1.400 5 3.700-4 2-5 .8"/>',
  undo: '<path d="M9 14L4 9l5-5"/><path d="M4 9h11a5 5 0 0 1 0 10h-4"/>',
  redo: '<path d="M15 14l5-5-5-5"/><path d="M20 9H9a5 5 0 0 0 0 10h4"/>',
  dice: '<rect x="4" y="4" width="16" height="16" rx="3"/><circle cx="9" cy="9" r="1.200"/><circle cx="15" cy="15" r="1.200"/><circle cx="15" cy="9" r="1.200"/><circle cx="9" cy="15" r="1.200"/>',
  reset: '<path d="M4 12a8 8 0 1 0 3-6.200"/><path d="M4 4v4.500h4.500"/>',
  save: '<path d="M12 3v12m0 0l-4-4m4 4l4-4"/><path d="M4 20h16"/>',
  load: '<path d="M12 15V3m0 0l-4 4m4-4l4 4"/><path d="M4 20h16"/>',
  plug: '<path d="M9 3v5M15 3v5"/><path d="M6 8h12v3a6 6 0 0 1-12 0z"/><path d="M12 17v4"/>',
  play: '<path d="M7 4l13 8-13 8z"/>',
  kick: '<circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="2.800"/>',
  snare: '<path d="M4 11h16v6H4z"/><path d="M7 8h10"/><path d="M8 11v6M12 11v6M16 11v6" opacity=".5"/>',
  metal: '<path d="M3 13c4-4 14-4 18 0z"/><path d="M12 13v7"/><path d="M8 20h8"/>',
  fm: '<circle cx="7.500" cy="12" r="3.500"/><circle cx="16.500" cy="12" r="3.500"/>',
  tone: '<path d="M12 3v12"/><circle cx="12" cy="18" r="2.800"/><path d="M7 7h10"/>',
  noise: '<path d="M2 12h2l1.500-5 2 10 2-12 2 14 2-10 2 7 1.500-4H22"/>',
  off: '<circle cx="12" cy="12" r="8"/><path d="M6.500 17.500l11-11"/>',
  other: '<circle cx="5" cy="12" r="1.600"/><circle cx="12" cy="12" r="1.600"/><circle cx="19" cy="12" r="1.600"/>',
};
export const icon = (n, size = 20) => `<svg viewBox="0 0 24 24" width="${size}" height="${size}" fill="none" stroke="currentColor" stroke-width="1.700" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${P[n] || P.other}</svg>`;
export const ICON_NAMES = Object.keys(P);
