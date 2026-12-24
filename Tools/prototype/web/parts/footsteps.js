// Footsteps on the stairs, a little before an agreed visit knocks (docs/demo/people-at-the-door.md,
// "What can you tell about them": what you hear through a shut door). It only listens to what
// the page is already told, so it keeps nothing and changes no rule.

// How long before the visit, in minutes of the game: about five real seconds on a phone.
export const LEAD_MINUTES = 10;
export const WORDS = '[Footsteps on the stairs]';

export default function footsteps(app) {
  const heard = new Set(); // visits already heard coming
  return {
    view(before, view) {
      const coming = view.mattress?.coming;
      if (!coming || view.phase !== 'awake') return;
      const away = coming.visitMinute - view.clock.minute;
      if (away <= 0 || away > LEAD_MINUTES) return;
      if (view.door.knocking || view.door.caller) return; // the next knock isn't this one's yet
      const visit = `${coming.customer} ${coming.visitMinute}`;
      if (heard.has(visit)) return;
      heard.add(visit);
      app.sound.play('HallSteps'); // somebody on a wooden stair, not the player's own step
      app.captions.sound(WORDS); // shown only with Sound captions on
    },
    runStarted() { heard.clear(); },
  };
}
