import test from "node:test"; import assert from "node:assert/strict"; import { fileURLToPath } from "node:url"; import { pico } from "./pico.mjs";
const UF2 = process.env.PROGRAM || fileURLToPath(new URL("./build/pickup.ino.uf2", import.meta.url));
// A piezo pickup on the analog input: each click is a decaying 80 kHz ring.
const p = pico(UF2), { mcu } = p; let out = "", t0 = 0, clicks = [], amp = 300, bias = 2048, n = 0;
mcu.uart[0].onByte = (b) => (out += String.fromCharCode(b));
mcu.adc.onADCRead = () => { mcu.adc.sampleAlarm.schedule(2000); n++; };
const done = mcu.adc.completeADCRead.bind(mcu.adc);
mcu.adc.completeADCRead = (v, e) => {
  const t = (p.now() - t0) / 1e6; let s = bias + 3 * Math.sin(n * 1.7);
  for (const c of clicks) if (t >= c && t < c + 0.4) s += amp * Math.exp(-(t - c) / 0.08) * Math.sin(2 * Math.PI * 80 * (t - c));
  done(Math.max(0, Math.min(4095, Math.round(s))), e);
};
p.run(100);
const ask = (c, a, b = 2048) => { clicks = c; amp = a; bias = b; out = ""; n = 0; t0 = p.now(); mcu.uart[0].feedByte(66); p.run(600, () => out.includes("\n")); return out.trim().split(",").map(Number); };
const near = (got, want, slack) => assert.ok(Math.abs(got - want) <= slack, `${got} is not near ${want}`);
test("quiet stem: every sample kept, no events", () => { const [kept, events, peak, rails] = ask([], 0); assert.deepEqual([kept, events, rails], [62500, 0, 0]); assert.ok(peak < 10); });
test("five clicks are counted as five", () => { const [kept, events, peak] = ask([10, 30, 55, 80, 110], 300); assert.deepEqual([kept, events], [62500, 5]); near(peak, 285, 20); });
test("two clicks inside the 1 ms gap count once", () => assert.equal(ask([40, 40.5], 300)[1], 1));
test("an overloaded amplifier is reported", () => assert.ok(ask([20], 3000)[3] > 0));
