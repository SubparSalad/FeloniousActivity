// Every press the game can turn down says why. Run: node --test refusals.test.mjs
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { dirname, join } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

// test-prototype.sh hands over the built game; by hand, the source is read.
const web = process.argv[2] ?? join(dirname(fileURLToPath(import.meta.url)), '..', 'web');
const { reasonText } = await import(pathToFileURL(join(web, 'words.js')).href);

test('a press that comes too late, or twice, still gets words', () => {
  for (const why of ['NoPacket', 'NotHaggling', 'NotTrimming']) assert.ok(reasonText(why), `no words for ${why}`);
});
