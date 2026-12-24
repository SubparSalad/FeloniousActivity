The browser game now keeps the parts of a save it doesn't read and writes them back. One corner can still lose such a part. A new harvest goes into a tray named "Tray" and the next number, and the page doesn't look at what it is carrying when it picks that name. If a save holds buds under the key `Tray3` that the page's own list of trays doesn't name, the page's second harvest takes the same key (the jar a run starts with is already `Tray1`, and the first harvest is `Tray2`), the page's own tray wins, and the carried one is gone for good. No save written by any page so far is like that: a tray the list names is read, not carried. It would take a newer page that keeps a tray somewhere else, or a save changed by hand. The fix is to skip keys that are carried when a tray gets its name (`Game.cpp`, where a harvest is put in a tray).

The same review named four moments the new test doesn't play: a run that ends in eviction and is started again, the sticker book of a save with carried parts, a save that is refused while such a run is on, and a run by the oldest rules. By reading the code all four are right.

Found: 2026-12-24
Where: browser prototype
