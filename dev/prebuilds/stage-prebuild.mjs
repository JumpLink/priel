#!/usr/bin/env node
// SPDX-FileCopyrightText: 2026 Pascal Garber
// SPDX-License-Identifier: MIT
//
// Stage a built libpriel and its typelib into npm/priel-<target>/prebuilds/<target>/.
//
//   stage-prebuild.mjs [--build-dir build] [--target linux-x64]   stage the host's target
//   stage-prebuild.mjs --facade                                   only put the LICENSE into the facade
//
// The target defaults to the host's and must be one targets.mjs declares, so a local build cannot
// invent a directory CI does not produce. Artifacts are looked up by the names targets.mjs lists,
// resolved through meson's symlinks, and what lands in the directory is exactly that set.

import { execFileSync } from 'node:child_process';
import { copyFileSync, existsSync, mkdirSync, readFileSync, realpathSync, rmSync, writeFileSync } from 'node:fs';
import { basename, join, resolve } from 'node:path';
import { ROOT, TARGETS, TYPELIB, platformDir, platformManifest, json, readVersion } from './targets.mjs';

const DARWIN_FLOOR = '15.0';

const args = process.argv.slice(2);
const option = (name, fallback) => {
  const i = args.indexOf(name);
  return i >= 0 && args[i + 1] ? args[i + 1] : fallback;
};
const run = (cmd, argv) => execFileSync(cmd, argv, { encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe'] });
const fail = (message) => {
  console.error(`stage-prebuild: ${message}`);
  process.exit(1);
};
const license = resolve(ROOT, 'LICENSES/LGPL-2.1-or-later.txt');

if (args.includes('--facade')) {
  copyFileSync(license, resolve(ROOT, 'npm/priel/LICENSE'));
  process.exit(0);
}

const hostTarget = `${process.platform}-${process.arch}`;
const target = option('--target', hostTarget);
const t = TARGETS.find((entry) => entry.target === target);
if (!t) fail(`\`${target}\` is not a declared target (${TARGETS.map((e) => e.target).join(', ')})`);
if (target !== hostTarget) fail(`cannot stage \`${target}\` on a ${hostTarget} host`);

const buildDir = resolve(ROOT, option('--build-dir', 'build'));
const sources = { [t.library]: join(buildDir, 'src', t.library), [TYPELIB]: join(buildDir, 'src', TYPELIB) };
const dest = resolve(ROOT, platformDir(target), 'prebuilds', target);

rmSync(dest, { recursive: true, force: true });
mkdirSync(dest, { recursive: true });
for (const [name, from] of Object.entries(sources)) {
  if (!existsSync(from)) fail(`${from} is missing; build first`);
  copyFileSync(realpathSync(from), join(dest, name));
}
const library = join(dest, t.library);

// The typelib names the library by its leaf; a typelib that disagrees loads nothing.
if (!readFileSync(join(dest, TYPELIB)).includes(t.library)) {
  fail(`${TYPELIB} does not record shared-library ${t.library}`);
}

let glibcRequires = null;
if (t.os === 'linux') {
  const dynamic = run('readelf', ['-d', library]);
  if (!dynamic.includes(`[${t.library}]`)) fail(`SONAME of ${library} is not ${t.library}`);
  if (/\((RPATH|RUNPATH)\)/.test(dynamic)) fail(`${library} carries an RPATH/RUNPATH; the build host's paths must not ship`);
  const versions = [...run('readelf', ['-V', library]).matchAll(/GLIBC_(\d+(?:\.\d+)+)/g)].map((m) => m[1]);
  glibcRequires = versions.sort((a, b) => a.localeCompare(b, 'en', { numeric: true })).at(-1) ?? null;
} else {
  relocateDarwin(library, t);
}

writeFileSync(
  resolve(ROOT, platformDir(target), 'package.json'),
  json(platformManifest(readVersion(), t, { glibcRequires })),
);
copyFileSync(license, resolve(ROOT, platformDir(target), 'LICENSE'));
console.log(`staged ${target} into ${dest}${glibcRequires ? ` (glibc >= ${glibcRequires})` : ''}`);

// A Mach-O names its dependencies by install path, the build host's Homebrew prefix. Rewrite them
// to @rpath/<leaf> and give the image @loader_path first (the GTK closure the app carries sits
// beside it), then Homebrew's prefix as the fallback.
function relocateDarwin(file, target) {
  const brew = target.cpu === 'arm64' ? '/opt/homebrew' : '/usr/local';
  const own = basename(file);
  const edit = (...argv) => run('install_name_tool', argv);
  edit('-id', `@rpath/${own}`, file);
  const deps = run('otool', ['-L', file]).split('\n').slice(1).map((l) => l.trim().split(' ')[0]).filter(Boolean);
  for (const dep of deps) {
    if (dep.startsWith('@') || dep.startsWith('/usr/lib/') || dep.startsWith('/System/')) continue;
    edit('-change', dep, `@rpath/${basename(dep)}`, file);
  }
  const loads = run('otool', ['-l', file]).split('\n');
  for (let i = 0; i < loads.length; i++) {
    if (!loads[i].includes('cmd LC_RPATH')) continue;
    const m = /path (.+) \(offset/.exec(loads[i + 2] ?? '');
    if (m) edit('-delete_rpath', m[1], file);
  }
  edit('-add_rpath', '@loader_path', file);
  edit('-add_rpath', `${brew}/lib`, file);
  run('codesign', ['--force', '--sign', '-', file]);
  verifyDarwin(file, own);
}

// The load test cannot catch a broken relocation: DYLD_LIBRARY_PATH and the Homebrew rpath find the
// library anyway. So the staged image itself is read back and must be exactly what relocateDarwin
// promises: its own @rpath id, no dependency on an absolute path (build tree, Cellar), and
// @loader_path as the first LC_RPATH. /usr/lib and /System stay absolute on purpose.
function verifyDarwin(file, own) {
  const problems = [];
  const id = run('otool', ['-D', file]).split('\n').map((l) => l.trim()).filter(Boolean).at(-1);
  if (id !== `@rpath/${own}`) problems.push(`install name is ${id}, expected @rpath/${own}`);

  // The first line is the file name; its own id is listed among the dependencies and checked above.
  const deps = run('otool', ['-L', file]).split('\n').slice(1).map((l) => l.trim().split(' ')[0]).filter(Boolean);
  for (const dep of deps) {
    if (dep.startsWith('@') || dep.startsWith('/usr/lib/') || dep.startsWith('/System/')) continue;
    problems.push(`dependency ${dep} is an absolute path${/\/Cellar\//.test(dep) ? ' into a Homebrew Cellar' : ''}`);
  }

  const loads = run('otool', ['-l', file]).split('\n');
  const rpaths = [];
  for (let i = 0; i < loads.length; i++) {
    if (!loads[i].includes('cmd LC_RPATH')) continue;
    const m = /path (.+) \(offset/.exec(loads[i + 2] ?? '');
    if (m) rpaths.push(m[1]);
  }
  if (rpaths[0] !== '@loader_path') problems.push(`first LC_RPATH is ${rpaths[0] ?? '(none)'}, expected @loader_path`);
  for (const rp of rpaths) if (/\/Cellar\//.test(rp)) problems.push(`LC_RPATH ${rp} is pinned into a Homebrew Cellar`);

  // A build on a newer runner stamps that OS as the minimum, and the image then refuses to load
  // below it; the floor is gjsify's (ADR 0074).
  const minos = loads.map((l) => /^\s*minos (\d+(?:\.\d+)*)/.exec(l)?.[1]).find(Boolean);
  if (!minos) problems.push('no LC_BUILD_VERSION minos found');
  else if (minos.localeCompare(DARWIN_FLOOR, 'en', { numeric: true }) > 0)
    problems.push(`requires macOS ${minos}, the floor is ${DARWIN_FLOOR}`);

  if (problems.length > 0) fail(`relocation of ${file} is broken:\n  ${problems.join('\n  ')}`);
}
