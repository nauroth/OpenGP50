// The phone remote is a static page, so it carries its own copies of the two files the web flasher owns:
//   docs/flasher/gp5flash.js and catalog.js. Edit those, then run `node docs/remote/sync.mjs`.
// Everything else in lib/ is the original: Launchpad copies it from here (its scripts/sync-libs.mjs).
// `node docs/remote/sync.mjs --check` fails when a copy is out of date (run by the tests).
import { readFileSync, writeFileSync, existsSync } from "node:fs";
const from = new URL("../flasher/", import.meta.url), lib = new URL("./lib/", import.meta.url);
const check = process.argv.includes("--check");
let stale = 0;
for (const name of ["gp5flash.js", "catalog.js"]) {
  const want = `// Copied from docs/flasher/${name}: edit that file, then run node docs/remote/sync.mjs.\n` + readFileSync(new URL(name, from), "utf8");
  const out = new URL(name, lib);
  if (!check) writeFileSync(out, want);
  else if (!existsSync(out) || readFileSync(out, "utf8") !== want) { console.error(`out of date: docs/remote/lib/${name}`); stale++; }
}
if (stale) process.exit(1);
if (!check) console.log("copied gp5flash.js and catalog.js into docs/remote/lib");
