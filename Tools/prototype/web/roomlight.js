// The color and strength of every light in the room, at each time of day. Numbers only: change one
// and the game shows it at the next load, with no picture rendered again.
//
// The room is a dreary place and the closet is the one warm spot in it, at every hour: by day the
// blinds are down and what gets in is gray, at dusk a little orange does, and at night there is the
// bare bulb and the street. The grow lamp never changes. docs/look/visual-style.md, "Tone by place".
//
// Each light is [red, green, blue, strength]. What comes after "export default" is strict JSON, so
// Tools/browser-art/rig.py reads this same file when it renders something in the room's light.
export default {
  "day": {
    "sky": [0.78, 0.88, 1.0, 0.16],
    "window": [0.78, 0.88, 1.0, 0.5],
    "bulb": [1.0, 0.6, 0.3, 0],
    "street": [0.22, 0.34, 0.62, 0]
  },
  "dusk": {
    "sky": [1.0, 0.72, 0.58, 0.05],
    "window": [1.0, 0.45, 0.16, 0.28],
    "bulb": [1.0, 0.6, 0.3, 0.22],
    "street": [0.22, 0.34, 0.62, 0.6]
  },
  "night": {
    "sky": [0.22, 0.34, 0.62, 0.05],
    "window": [1.0, 0.45, 0.16, 0],
    "bulb": [1.0, 0.6, 0.3, 0.55],
    "street": [0.22, 0.34, 0.62, 1.0]
  },
  "lamp": [1.0, 0.8, 0.55, 0.42]
};
