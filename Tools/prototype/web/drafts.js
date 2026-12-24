// What your hands were in the middle of: a name half typed, leaves already cut. The rules
// don't keep either, so this browser does, until the job is done or another run starts.

import { store } from './settings.js';

export const NAME_DRAFT = 'fa.nameDraft';
export const TRIM_DRAFT = 'fa.trimDraft';

// Each pot has its own cuts, so a look at another plant keeps this one's.
export const trimDraft = (pot = 'Pot1') => (pot === 'Pot1' ? TRIM_DRAFT : `${TRIM_DRAFT}.${pot}`);

export const clearDrafts = () => {
  store.write(NAME_DRAFT, null);
  for (const pot of ['Pot1', 'Pot2', 'Pot3']) store.write(trimDraft(pot), null);
};
