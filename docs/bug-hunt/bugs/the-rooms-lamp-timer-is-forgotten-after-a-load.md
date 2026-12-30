The PC room's lamp timer lives only while the game is open: the pot's `bOnTimer` and `TimerHours` are set when a
seed is sown and are not saved. Pots are not saved yet, so nobody can meet this today. Once they are, a Maui Wowie
loaded from a save would have no timer. Its lamp would stay as it was left, and left on it never gets another whole
night, grows male flowers and seeds itself. The timer has to be saved, or set again on loading, before pot saving is
switched on. The timer comes with pull request 507.

Found: 2026-12-30
Where: saves
