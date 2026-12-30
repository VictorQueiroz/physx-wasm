import { readFileSync } from "node:fs";
import { it, expect } from "vitest";
import { capacity } from "./run";
import { frames, initial, world } from "./world";
it("reserves a core and respects low memory and missing workers", () => {
  expect(capacity(2, true)).toBe(false);
  expect(capacity(4, false)).toBe(false);
  expect(capacity(8, true, 2)).toBe(false);
  expect(capacity(4, true)).toBe(true);
});
it("replays both real reactors identically in shared and ordinary position buffers", () => {
  const module = new WebAssembly.Module(
    readFileSync(
      new URL(import.meta.resolve("@physx-wasm/core/physx-wasm.wasm")),
    ),
  );
  for (const trial of [0, 1]) {
    const xy = initial(trial);
    const shared = new Float32Array(new SharedArrayBuffer(xy.byteLength));
    shared.set(xy);
    const a = world(module, xy),
      b = world(module, shared);
    try {
      for (let i = 0; i < frames; i++) expect(a.advance()).toEqual(b.advance());
      expect(xy[1]).toBeCloseTo(0.5, 1);
    } finally {
      a.close();
      b.close();
    }
  }
});
