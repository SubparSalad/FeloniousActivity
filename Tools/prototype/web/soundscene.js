// What the game's state says about sound. Most sounds belong to a touch and are played where it is
// handled. The ones here belong to a change: a day that ends, a rent that is paid, a step to the door.
// Nothing here makes a noise. It only compares two moments, so a test can run it without a browser.

// Only what matters to sound, taken from the page each time it draws.
export function sceneOf({ view, spot, open, still }) {
  const caller = view.door && view.door.caller;
  return {
    phase: view.phase || 'title',
    spot,
    open: open || '',
    still: Boolean(still),
    offer: caller && caller.status === 'Haggling' ? `${caller.customer} ${caller.offerCents}` : '',
    named: (view.trays || []).filter((tray) => tray.product).length,
    // The day's page is only reached on rent day when the rent was there: without it, you're out.
    rent: Boolean(view.summary) && view.summary.weekday === view.summary.rentWeekday,
    lamp: Boolean(view.closet && view.closet.opened),
  };
}

// The sounds between one moment and the next: [name, seconds to wait].
export function soundsBetween(before, now) {
  if (!before) return [];
  if (before.phase !== now.phase) {
    if (now.phase === 'evicted') return [['Evicted', 0.2]];
    if (now.phase === 'summary') return [['LightsOut', 0], now.rent ? ['RentPaid', 1.3] : ['DayEnd', 1.3]];
    if (now.phase === 'awake') return [[before.phase === 'summary' ? 'Wake' : 'Start', 0]];
    return [];
  }
  if (now.phase !== 'awake') return [];
  const heard = [];
  if (now.offer && now.offer !== before.offer) heard.push(['Offer', 0.12]);
  if (before.open !== now.open) {
    if (now.open === 'trim') heard.push(['Harvest', 0]);
    if (now.open === 'station') heard.push(['ScaleOpen', 0]);
  }
  if (now.named > before.named && before.open === 'naming') heard.push(['Marker', 0]);
  if (before.spot !== now.spot && !now.open) heard.push(['Step', 0]);
  return heard;
}
