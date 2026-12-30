import { WASI } from "@bjorn3/browser_wasi_shim";
import binary from "@physx-wasm/core/physx-wasm.wasm?url";

interface Reactor extends WebAssembly.Exports {
  memory: WebAssembly.Memory;
  _initialize(): void;
  open(): number;
  box(x: number, y: number, z: number, half: number): number;
  step(dt: number): number;
  coordinate(id: number, axis: number): number;
  close(): void;
}
export const boxes = 40;
export const frames = 60;
export const steps = 6;
export function initial(trial: number) {
  const xy = new Float32Array(boxes * 2);
  for (let i = 0; i < boxes; i++) {
    xy[i * 2] =
      ((i % 8) - 3.5) * 1.1 + (trial && Math.floor(i / 8) % 2 ? 0.22 : 0);
    xy[i * 2 + 1] = 2 + trial * 2 + Math.floor(i / 8) * 1.2;
  }
  return xy;
}

export async function loadModule(signal: AbortSignal) {
  const response = await fetch(binary, { signal });
  if (!response.ok) throw new Error("PhysX download failed");
  return WebAssembly.compile(await response.arrayBuffer());
}

export function world(module: WebAssembly.Module, xy: Float32Array) {
  const wasi = new WASI([], [], []);
  const instance = new WebAssembly.Instance(module, {
    wasi_snapshot_preview1: wasi.wasiImport,
  });
  const api = instance.exports as Reactor;
  wasi.initialize({ exports: api });
  if (!api.open()) throw new Error("PhysX failed to open");
  for (let i = 0; i < boxes; i++) {
    if (api.box(xy[2 * i], xy[2 * i + 1], 0, 0.5) !== i) {
      api.close();
      throw new Error("Cannot add box");
    }
  }
  return {
    advance() {
      for (let n = 0; n < steps; n++)
        if (!api.step(1 / 120)) throw new Error("PhysX step failed");
      for (let i = 0; i < xy.length; i++) xy[i] = api.coordinate(i >> 1, i % 2);
      return xy;
    },
    close: () => api.close(),
  };
}
