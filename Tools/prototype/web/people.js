// The people who come to the door, as SVG text. Each one hangs from the point
// (0, 0) at the middle of the top of their head, and looks at you.

// The three regulars, as gray boxes with one thing each that is theirs: a
// windbreaker and a grocery bag, a hoodie, a long coat and a watch. All adults.
const PEOPLE = {
  Lenny: () => `<path d="M-46 320 C-50 170 -44 92 -28 78 L28 78 C44 92 50 170 46 320 Z" fill="#5d6d63" stroke="#8ba091"/>
    <path d="M0 78 V320" stroke="#8ba091" stroke-width="2" stroke-dasharray="6 3"/>
    <path d="M-28 78 C-14 90 14 90 28 78 L20 70 L-20 70 Z" fill="#6f8176"/>
    <ellipse cx="0" cy="38" rx="25" ry="31" fill="#b59a84"/>
    <path d="M-25 32 C-27 22 -24 14 -18 12 M25 32 C27 22 24 14 18 12" stroke="#d4d4d0" stroke-width="7" fill="none" stroke-linecap="round"/>
    <path d="M-13 54 C-6 47 6 47 13 54" stroke="#d4d4d0" stroke-width="5" fill="none" stroke-linecap="round"/>
    <path d="M-11 36 h5 M6 36 h5" stroke="#3b2f27" stroke-width="3" stroke-linecap="round"/>
    <path d="M-9 60 C-3 63 3 63 9 60" stroke="#7a5e4d" stroke-width="2" fill="none"/>
    <path d="M-40 168 L-8 168 L-10 232 L-42 232 Z" fill="#c9bba0" stroke="#a39475"/><path d="M-33 168 C-32 154 -16 154 -15 168" fill="none" stroke="#a39475" stroke-width="3"/>`,
  Kai: () => `<path d="M-44 320 C-48 180 -42 104 -26 88 L26 88 C42 104 48 180 44 320 Z" fill="#54607a" stroke="#8291b3"/>
    <path d="M-31 88 C-38 44 -28 6 0 4 C28 6 38 44 31 88 C16 100 -16 100 -31 88 Z" fill="#48536b" stroke="#8291b3"/>
    <ellipse cx="0" cy="46" rx="21" ry="29" fill="#9c7a61"/>
    <path d="M-20 34 C-12 22 12 20 20 34 C14 14 -14 14 -20 34 Z" fill="#2e2620"/>
    <path d="M-10 44 h5 M5 44 h5" stroke="#241b16" stroke-width="3" stroke-linecap="round"/>
    <path d="M-8 60 C-3 66 4 66 9 59" stroke="#5e4334" stroke-width="2.2" fill="none"/>
    <path d="M-9 98 V136 M9 98 V130" stroke="#c4cde0" stroke-width="2.4" stroke-linecap="round"/>
    <rect x="-20" y="150" width="22" height="15" fill="none" stroke="#6d7b9c" stroke-dasharray="3 3"/>`,
  Nadia: () => `<path d="M-42 320 C-44 190 -38 104 -24 88 L24 88 C38 104 44 190 42 320 Z" fill="#4c454f" stroke="#83788a"/>
    <path d="M-16 88 L0 150 L16 88 Z" fill="#d8d3da"/><path d="M-24 88 L-6 158 M24 88 L6 158" stroke="#83788a" stroke-width="3"/>
    <path d="M-26 52 C-32 4 32 4 26 52 L27 74 C20 84 16 60 16 44 L-16 44 C-16 60 -20 84 -27 74 Z" fill="#2b2426"/>
    <ellipse cx="0" cy="46" rx="20" ry="28" fill="#a7836b"/>
    <path d="M-20 38 C-14 18 14 18 20 38 C10 28 -10 28 -20 38 Z" fill="#2b2426"/>
    <path d="M-11 44 h6 M5 44 h6" stroke="#241b16" stroke-width="2.6" stroke-linecap="round"/>
    <path d="M-7 62 h14" stroke="#6b4a3b" stroke-width="2.2" stroke-linecap="round"/>
    <path d="M-36 176 C-22 168 -8 170 4 178" stroke="#a7836b" stroke-width="10" fill="none" stroke-linecap="round"/>
    <rect x="-16" y="165" width="12" height="12" rx="3" fill="#cfd6df" stroke="#7c8794"/>`,
};

export function person(name) {
  return (PEOPLE[name] || PEOPLE.Lenny)();
}
