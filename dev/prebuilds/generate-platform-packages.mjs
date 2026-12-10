#!/usr/bin/env node
// SPDX-FileCopyrightText: 2026 Pascal Garber
// SPDX-License-Identifier: MIT
//
// The npm manifests under npm/ are generated, never written by hand: --check (the default) fails
// when a committed file differs from what targets.mjs emits, --write regenerates them.

import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { ROOT, generatedFiles, readVersion } from './targets.mjs';

const args = process.argv.slice(2);
const unknown = args.filter((a) => !['--check', '--write'].includes(a));
if (unknown.length > 0) {
  console.error(`generate-platform-packages: unknown argument(s) ${unknown.join(', ')}`);
  process.exit(2);
}
const write = args.includes('--write');
const files = generatedFiles(readVersion());
const stale = [];

for (const [rel, want] of Object.entries(files)) {
  const path = resolve(ROOT, rel);
  const have = existsSync(path) ? readFileSync(path, 'utf8') : null;
  if (have === want) continue;
  if (write) {
    mkdirSync(dirname(path), { recursive: true });
    writeFileSync(path, want);
    console.log(`wrote ${rel}`);
  } else {
    stale.push(rel);
  }
}

if (stale.length > 0) {
  console.error(`generate-platform-packages --check: ${stale.length} file(s) differ from the generator:`);
  for (const rel of stale) console.error(`  ${rel}`);
  console.error('Run: node dev/prebuilds/generate-platform-packages.mjs --write');
  process.exit(1);
}
if (!write) console.log(`generate-platform-packages: ${Object.keys(files).length} files match.`);
