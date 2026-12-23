// What your hands were in the middle of: a name half typed, leaves already cut. The rules
// don't keep either, so this browser does, until the job is done or another run starts.

import { store } from './settings.js';

export const NAME_DRAFT = 'fa.nameDraft';
export const TRIM_DRAFT = 'fa.trimDraft';

export const clearDrafts = () => { store.write(NAME_DRAFT, null); store.write(TRIM_DRAFT, null); };
