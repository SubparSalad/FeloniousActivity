// What a save holds, read without the game: its sections, each with its kind, key, version and
// bytes. A save is the text core.exportSave() gives. Under the text it is the same file the PC game
// writes (Plugins/FeloniousSim/Saving.md): "FASV", the layout, the kind of file, the save's count,
// the sections in order of kind and key, and a checksum over all of it.
//
// carried.test.mjs uses read() and write() to put sections the page doesn't know into a save and
// to look for them afterwards. On its own it lists a save:
//
// Usage: node save-sections.mjs <file with a save's text>

import { readFileSync } from 'node:fs';
import { pathToFileURL } from 'node:url';

const MAGIC = 'FASV';
const SNAPSHOT = 1; // the kind of file: a whole save

const TABLE = Array.from({ length: 256 }, (_, byte) => {
  let value = byte;
  for (let bit = 0; bit < 8; bit += 1) value = value & 1 ? 0xedb88320 ^ (value >>> 1) : value >>> 1;
  return value >>> 0;
});

// The checksum the save ends in (CRC-32, as in SaveStore.cpp).
export function checksum(bytes) {
  let crc = 0xffffffff;
  for (const byte of bytes) crc = TABLE[(crc ^ byte) & 0xff] ^ (crc >>> 8);
  return (crc ^ 0xffffffff) >>> 0;
}

// A save's text, taken apart. numbers is what follows the first dot: a Sandbox run's own numbers,
// which are the page's and not part of the save.
export function read(text) {
  const [letters, ...rest] = String(text).replace(/\s+/g, '').split('.');
  const bytes = Buffer.from(letters, 'base64url');
  if (bytes.length < 24 || bytes.toString('latin1', 0, 4) !== MAGIC) throw new Error('not a save');
  if (bytes.readUInt32LE(bytes.length - 4) !== checksum(bytes.subarray(0, bytes.length - 4))) throw new Error('the checksum is wrong');
  if (bytes.readUInt16LE(6) !== SNAPSHOT) throw new Error('not a whole save');
  const save = { layout: bytes.readUInt16LE(4), count: bytes.readBigUInt64LE(8), sections: [], numbers: rest.join('.') };
  const sections = bytes.readUInt32LE(16);
  let at = 20;
  for (let index = 0; index < sections; index += 1) {
    const kind = bytes.readUInt16LE(at);
    const keySize = bytes.readUInt16LE(at + 2);
    const key = bytes.toString('latin1', at + 4, at + 4 + keySize);
    at += 4 + keySize;
    const version = bytes.readUInt16LE(at);
    const size = bytes.readUInt32LE(at + 2);
    save.sections.push({ kind, key, version, bytes: Buffer.from(bytes.subarray(at + 6, at + 6 + size)) });
    at += 6 + size;
  }
  if (at !== bytes.length - 4) throw new Error('the sections do not fill the save');
  return save;
}

// The other way round. The sections go in the order the game writes them, by kind and then by key.
export function write({ layout, count, sections, numbers = '' }) {
  const sorted = [...sections].sort((a, b) => a.kind - b.kind || Buffer.compare(Buffer.from(a.key, 'latin1'), Buffer.from(b.key, 'latin1')));
  const head = Buffer.alloc(20);
  head.write(MAGIC, 0, 'latin1');
  head.writeUInt16LE(layout, 4);
  head.writeUInt16LE(SNAPSHOT, 6);
  head.writeBigUInt64LE(BigInt(count), 8);
  head.writeUInt32LE(sorted.length, 16);
  const parts = [head];
  for (const section of sorted) {
    const key = Buffer.from(section.key, 'latin1');
    const prefix = Buffer.alloc(4 + key.length + 6);
    prefix.writeUInt16LE(section.kind, 0);
    prefix.writeUInt16LE(key.length, 2);
    key.copy(prefix, 4);
    prefix.writeUInt16LE(section.version, 4 + key.length);
    prefix.writeUInt32LE(section.bytes.length, 6 + key.length);
    parts.push(prefix, section.bytes);
  }
  const body = Buffer.concat(parts);
  const end = Buffer.alloc(4);
  end.writeUInt32LE(checksum(body), 0);
  return Buffer.concat([body, end]).toString('base64url') + (numbers ? `.${numbers}` : '');
}

// The one section of a kind and key, or undefined.
export const find = (save, kind, key = '') => save.sections.find((section) => section.kind === kind && section.key === key);

// The names the PC game gives its kinds, for the list below. The browser game's own two follow.
function names() {
  const known = new Map([[60000, 'Extras (browser only)'], [60001, 'Stickers (browser only)']]);
  try {
    const header = readFileSync(new URL('../../../Plugins/FeloniousSim/Source/FeloniousSim/Public/Saving/SaveSections.h', import.meta.url), 'utf8');
    const [, kinds = ''] = header.match(/namespace Section\s*\{([\s\S]*?)\n\t\}/) ?? [];
    for (const [, name, kind] of kinds.matchAll(/std::uint16_t (\w+) = (\d+);/g)) known.set(Number(kind), name);
  } catch { /* the list still shows every number */ }
  return known;
}

if (process.argv[1] && import.meta.url === pathToFileURL(process.argv[1]).href) {
  if (!process.argv[2]) {
    console.error('Usage: node save-sections.mjs <file with a save\'s text>');
    process.exit(2);
  }
  const save = read(readFileSync(process.argv[2], 'utf8'));
  const known = names();
  console.log(`layout ${save.layout}, saved ${save.count} times, ${save.sections.length} sections${save.numbers ? `, own numbers: ${save.numbers}` : ''}`);
  for (const section of save.sections) {
    console.log(`${String(section.kind).padStart(5)}  ${(known.get(section.kind) ?? '(a kind this list does not know)').padEnd(24)}  ${JSON.stringify(section.key).padEnd(12)}  version ${section.version}  ${section.bytes.length} bytes`);
  }
}
