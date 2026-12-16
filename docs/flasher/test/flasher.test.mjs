// Tests for gp5flash.js against a simulated pedal (the same model as tools/test_gp5tool.py's FakePedal).
//   node --test docs/flasher/test/
// Golden check: the frames for a given image must equal what tools/gp5tool.py sends (golden.json, written
// by tools/web_flasher_golden.py).
import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync, existsSync } from "node:fs";
import * as F from "../gp5flash.js";
import { FakePedal } from "./fakepedal.mjs";

Object.assign(F.Timing, { reply: 10, ack: 10, begin: 10, final: 10, beginSettle: 0, settle: 0, retryDelay: 0, reenum: 60, poll: 1 });

// smallest sections the checks accept (as tools/test_gp5tool.py's tiny_app / tiny_dsp)
function tinyApp(n = 0x200) {
  const a = new Uint8Array(n).fill(0xFF);
  for (let o = 0; o < 0xA4; o += 4) { const w = ((0x48 << 24) | ((0x108 - o) >> 1)) >>> 0; a.set([w >>> 24, (w >> 16) & 255, (w >> 8) & 255, w & 255], o); }
  a.set([0xC9, 0xBD, 0xBE, 0xB0], 0xC0);
  return a;
}
function tinyDsp(len = 0xC348) {
  const d = new Uint8Array(len).fill(0xFF);
  d.set(new TextEncoder().encode("V106"), 8); d.set([0x00, 0x44, 0, 0], 12); d.fill(0, 16, 0x400);
  d.set([0x00, 0x80, 0x00, 0x20, 0x09, 0x44, 0, 0], 0x400); d.fill(0, 0x408, 0x508);
  return d;
}
function makeImage(sections) {          // as gp5tool.make_image
  const parts = F.LAYOUT.filter(([t]) => sections[t]).map(([t, flash]) => [t, flash, sections[t]]);
  const total = 0x38 + 16 * parts.length + parts.reduce((s, p) => s + p[2].length, 0);
  const img = new Uint8Array(total), dv = new DataView(img.buffer);
  dv.setUint32(0, 0x57465448, true); dv.setUint16(6, 1, true); dv.setUint32(8, total, true);
  img.set(new TextEncoder().encode("GP-5"), 0x0C); img.set([0x56, 0, 0, 0], 0x1C); img[0x22] = parts.length;
  let off = 0, pos = 0x38 + 16 * parts.length;
  parts.forEach(([t, flash, d], i) => {
    const o = 0x38 + 16 * i; dv.setUint16(o, F.storedCrc(d), true); img[o + 3] = t;
    dv.setUint32(o + 4, flash, true); dv.setUint32(o + 8, off, true); dv.setUint32(o + 12, d.length, true);
    img.set(d, pos); pos += d.length; off += d.length;
  });
  dv.setUint32(0x24, off, true);
  return img;
}
const SMALL = [[0x63, tinyDsp()], [0x65, new Uint8Array(5000)]];
const say = () => {};

test("images: a partial image is accepted, in the pedal's order", () => {
  const { sections, lines } = F.inspect(makeImage({ 0x62: tinyApp(), 0x63: tinyDsp() }));
  assert.deepEqual(sections.map(([t]) => t), [0x63, 0x62]);
  assert.deepEqual(lines.map((l) => l.name), ["dsp", "app"]);
});

test("images: corrupt, truncated, foreign and unbootable images are refused", () => {
  const good = makeImage({ 0x62: tinyApp(), 0x63: tinyDsp() });
  const flip = good.slice(); flip[good.length - 10] ^= 1;
  for (const bad of [flip, good.slice(0, -1), new TextEncoder().encode("hello".repeat(20)), new Uint8Array(0)])
    assert.throws(() => F.inspect(bad), F.Problem);
  assert.throws(() => F.inspect(makeImage({ 0x62: new Uint8Array(4096) })), /would not boot/);
});

test("images: the release images and Valeton's image (when present) check out like in gp5tool", () => {
  const g = new URL("./golden.json", import.meta.url);
  if (!existsSync(g)) return;
  for (const [rel, want] of Object.entries(JSON.parse(readFileSync(g)).inspect)) {
    const path = new URL("../../../" + rel, import.meta.url);           // paths are relative to the repo root
    if (!existsSync(path)) continue;
    const got = F.inspect(new Uint8Array(readFileSync(path))).lines.map((l) => [l.name, l.bytes, l.stock]);
    assert.deepEqual(got, want, path);
  }
});

test("wire: every frame equals gp5tool's for the same section", () => {
  const g = new URL("./golden.json", import.meta.url);
  assert.ok(existsSync(g), "run tools/web_flasher_golden.py first");
  const golden = JSON.parse(readFileSync(g));
  const data = Uint8Array.from(Buffer.from(golden.section_hex, "hex"));
  const got = F.buildUpdateStream(data, golden.type).map(([, m]) => Buffer.from(m).toString("hex"));
  assert.deepEqual(got, golden.frames_hex);
});

test("flash: from the stock firmware; data arrives exactly, image ended, restart command sent", async () => {
  const p = new FakePedal(F.MODE_STOCK);
  assert.equal(await F.flash(p, SMALL, say, undefined, "gp5"), F.MODE_STOCK);
  for (const [t, d] of SMALL) assert.deepEqual(p.written[t], d);
  assert.ok(p.ended); assert.ok(p.sentCmds.includes("17,111"));          // 11 6F
});

test("flash: from the open firmware, app section, comes back as open firmware", async () => {
  const p = new FakePedal(F.MODE_OPEN);
  assert.equal(await F.flash(p, [[0x62, tinyApp(40000)]], say, undefined, "gp5"), F.MODE_OPEN);
});

test("flash: already in update mode, no restart command", async () => {
  const p = new FakePedal(F.MODE_LOADER);
  await F.flash(p, SMALL, say, undefined, "gp5");
  assert.ok(!p.sentCmds.includes("17,111"));
});

test("flash: refused packets are repeated and the data is still exact", async () => {
  const p = new FakePedal(F.MODE_STOCK, { nakEvery: 97 });
  const log = [];
  await F.flash(p, SMALL, (s) => log.push(s), undefined, "gp5");
  for (const [t, d] of SMALL) assert.deepEqual(p.written[t], d);
  assert.ok(log.some((l) => l.includes("repeated")));
});

test("flash: a stall at the erase says nothing was written", async () => {
  const p = new FakePedal(F.MODE_LOADER, { stallBegin: true });
  await assert.rejects(F.flash(p, SMALL, say, undefined, "gp5"), (e) => e instanceof F.Problem && /Nothing was written/.test(e.message));
  assert.deepEqual(p.written, {});
});

test("flash: a refused erase (error 01) isn't called a stall", async () => {
  const p = new FakePedal(F.MODE_LOADER, { nakBegin: true });
  await assert.rejects(F.flash(p, SMALL, say, undefined, "gp5"), (e) => /error code 01/.test(e.message) && /version check/.test(e.message) && !/stalling/.test(e.message));
  assert.deepEqual(p.written, {}); assert.equal(p.ended, false);
});

test("version check: Valeton Suite's frame, and the version to announce", () => {
  assert.equal(Buffer.from(F.versionCheck("V103")).toString("hex"), "f0010f0001000000070101060905060301030003030000f7");
  const te = new TextEncoder();
  const crc32 = (b) => { let c = ~0; for (const v of b) { c ^= v; for (let k = 0; k < 8; k++) c = c & 1 ? (c >>> 1) ^ 0xEDB88320 : c >>> 1; } return ~c >>> 0; };
  const le = (v) => [v & 255, (v >>> 8) & 255, (v >>> 16) & 255, v >>> 24];
  const app = (version) => { const j = te.encode(JSON.stringify({ id: "x", name: "X", version })), n = (j.length + 4) & ~3;
    return Uint8Array.from([...tinyApp(0x200), ...te.encode("GP5META1"), ...le(n), ...j, ...new Uint8Array(n - j.length), ...le(crc32(j))]); };
  const dsp = new Uint8Array(0x500); dsp.set(te.encode("V106"), 8);
  for (const [v, want] of [["1.3.0", "V130"], ["2.0.0-beta.1", "V200"], ["1.12.3", "V193"]]) assert.equal(F.updateVersion([[0x63, dsp], [0x62, app(v)]]), want);
  assert.equal(F.updateVersion([[0x63, dsp], [0x62, tinyApp(0x200)]]), "V106");
  assert.equal(F.updateVersion([[0x62, tinyApp(0x200)]]), "V130");
});

test("flash: a pedal that wants a version check gets it before ENTER", async () => {
  const p = new FakePedal(F.MODE_LOADER, { wantsVersion: ["V130"] });
  await F.flash(p, SMALL, say, null, "gp5", "V130");
  assert.deepEqual(p.checks, ["V130"]); assert.ok(p.ended);
  assert.ok(p.sentCmds.indexOf("17,105") < p.sentCmds.indexOf("17,96"));
  for (const [t, d] of SMALL) assert.deepEqual(p.written[t], d);
});

test("flash: a refused version is followed by the known one; then it gives up with nothing written", async () => {
  const p = new FakePedal(F.MODE_LOADER, { wantsVersion: ["V130"] });
  await F.flash(p, SMALL, say, null, "gp5", "V100");
  assert.deepEqual(p.checks, ["V100", "V130"]); assert.ok(p.ended);
  const q = new FakePedal(F.MODE_LOADER, { wantsVersion: [] });
  await assert.rejects(F.flash(q, SMALL, say, null, "gp5", "V100"), (e) => /V100, V130/.test(e.message) && /Nothing was written/.test(e.message));
  assert.deepEqual(q.written, {}); assert.equal(q.ended, false);
});

test("flash: dying mid-section reports INCOMPLETE and never ends the image", async () => {
  const p = new FakePedal(F.MODE_LOADER, { dieAt: 500 });
  await assert.rejects(F.flash(p, SMALL, say, undefined, "gp5"), (e) => /INCOMPLETE/.test(e.message) && /Recovery/.test(e.message));
  assert.ok(!p.ended);
});

test("flash: no pedal, and a pedal that does not answer", async () => {
  const p = new FakePedal(); p.present = false;
  await assert.rejects(F.flash(p, SMALL, say, undefined, "gp5"), /No GP-5 found/);
  const m = new FakePedal(F.MODE_STOCK, { mute: true });
  await assert.rejects(F.flash(m, SMALL, say, undefined, "gp5"), /didn't show up in update mode/);
});

test("flash: staying in update mode afterwards, and a silent app afterwards, are reported as such", async () => {
  assert.equal(await F.flash(new FakePedal(F.MODE_STOCK, { stayInLoader: true }), SMALL, say, undefined, "gp5"), F.MODE_LOADER);
  assert.equal(await F.flash(new FakePedal(F.MODE_STOCK, { after: F.MODE_SILENT }), SMALL, say, undefined, "gp5"), F.MODE_SILENT);
});

test("ports: input and output names pair up across systems", () => {
  assert.equal(F.portBase("GP-5 Open FW:GP-5 Open FW MIDI 1 16:0"), "GP-5 Open FW");
  assert.equal(F.portBase("GP-5 Open FW 2"), "GP-5 Open FW");
  assert.equal(F.portBase("OpenGP5:OpenGP5 MIDI 1 16:0"), "OpenGP5");
  assert.equal(F.portBase("OpenGP5 2"), "OpenGP5");
  assert.equal(F.portBase("GP-5"), "GP-5");
});

// ---- OpenGP50 (REQ-ID-2): an image goes only to a pedal of its own board
class NamedPedal extends FakePedal {               // port names follow the mode: { mode: name }
  constructor(names, mode, o) { super(mode, o); this.byMode = names; }
  async names() { return this.present ? [this.byMode[this.mode]] : []; }
}
const GP50 = { [F.MODE_STOCK]: "GP-50:GP-50 MIDI 1 20:0", [F.MODE_LOADER]: "GP-50:GP-50 MIDI 1 20:0", [F.MODE_OPEN]: "OpenGP50:OpenGP50 MIDI 1 20:0" };
const sent = (p, a, b) => p.sentCmds.includes(`${a},${b}`);

test("board of a port", () => {
  for (const n of ["GP-5", "GP-5:GP-5 MIDI 1 16:0", "OpenGP5", "GP-5 Open FW 1"]) assert.equal(F.boardOfPort(n), "gp5", n);
  for (const n of ["GP-50 0", "OpenGP50", "OpenGP50 2", "MIDIIN2 (GP-50)"]) assert.equal(F.boardOfPort(n), "gp50", n);
  for (const n of ["GP-50 Bluetooth", "OpenGP50 Bluetooth", "GP-500", "Other"]) assert.equal(F.boardOfPort(n), null, n);
  assert.equal(F.isOpenPort("OpenGP50"), false);                                 // upstream's names stay as they were
});

test("image board from the product field and the metadata block", () => {
  assert.equal(F.inspect(makeImage({ 0x62: tinyApp() })).board, "gp5");
  const gp50 = makeImage({ 0x62: tinyApp() }); gp50.set(new TextEncoder().encode("GP-50"), 0x0C);
  assert.equal(F.inspect(gp50).board, "gp50");
  const json = new TextEncoder().encode('{"id":"t","name":"t","version":"1.0.0","board":"gp50"}');
  const body = new Uint8Array(json.length + 1 + (-(json.length + 1) & 3)); body.set(json);
  const block = new Uint8Array(16 + body.length), dv = new DataView(block.buffer);
  block.set(new TextEncoder().encode("GP5META1")); dv.setUint32(8, body.length, true); block.set(body, 12);
  let c = 0xFFFFFFFF; for (const v of json) { c ^= v; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; }
  dv.setUint32(12 + body.length, (c ^ 0xFFFFFFFF) >>> 0, true);
  const app = tinyApp(0x1000); app.set(block, 0x400);
  assert.throws(() => F.inspect(makeImage({ 0x62: app })), /metadata says GP-50/);  // header GP-5, metadata gp50
  const ok = makeImage({ 0x62: app }); ok.set(new TextEncoder().encode("GP-50"), 0x0C);
  assert.equal(F.inspect(ok).board, "gp50");
});

test("a GP-5 image never reaches a GP-50", async () => {
  for (const mode of [F.MODE_STOCK, F.MODE_OPEN, F.MODE_LOADER]) {
    const p = new NamedPedal(GP50, mode);
    await assert.rejects(F.flash(p, SMALL, say, undefined, "gp5"), /pedal on .* is a GP-50/);
    assert.equal(sent(p, 0x11, 0x6F) || sent(p, 0x11, 0x60), false);
  }
});

test("a GP-50 image never reaches a GP-5, and needs its board named", async () => {
  const p = new FakePedal(F.MODE_STOCK);
  await assert.rejects(F.flash(p, SMALL, say, undefined, "gp50"), /is a GP-5/);
  await assert.rejects(F.flash(p, SMALL, say), /which board/);
  assert.equal(sent(p, 0x11, 0x6F), false);
});

test("a GP-50 image goes to a GP-50, and the loader's name is checked too", async () => {
  assert.equal(await F.flash(new NamedPedal(GP50, F.MODE_STOCK), SMALL, say, undefined, "gp50"), F.MODE_STOCK);
  const p = new NamedPedal({ [F.MODE_STOCK]: "GP-50 0", [F.MODE_LOADER]: "GP-5" }, F.MODE_STOCK);
  await assert.rejects(F.flash(p, SMALL, say, undefined, "gp50"), /is a GP-5/);
  assert.equal(sent(p, 0x11, 0x60), false);
});
