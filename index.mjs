import { readFile } from "node:fs/promises";
import { WASI } from "node:wasi";

let compiled;
async function reactor() {
  compiled ??= readFile(new URL("./physx-wasm.wasm", import.meta.url))
    .then(bytes => WebAssembly.compile(bytes));
  const module = await compiled;
  if (WebAssembly.Module.imports(module).some(i => i.module !== "wasi_snapshot_preview1")) {
    throw new Error("Unexpected non-WASI import");
  }
  const wasi = new WASI({ version: "preview1", args: [], env: {}, returnOnExit: true });
  // Keep a JS call frame between WASM and native fd_write. Direct calls on
  // Node 22 can crash during GC while WASI allocates output buffers.
  const imports = {
    ...wasi.wasiImport,
    fd_write: (...args) => wasi.wasiImport.fd_write(...args),
  };
  const instance = await WebAssembly.instantiate(module, { wasi_snapshot_preview1: imports });
  wasi.initialize(instance);
  return instance.exports;
}

export async function verify() {
  const failures = (await reactor()).port_physx_smoke();
  if (failures !== 0) throw new Error(`PhysX verification failed: ${failures}`);
}

export async function createWorld() {
  let api = await reactor();
  if (!api.open()) throw new Error("Cannot initialize PhysX");
  function active() {
    if (!api) throw new Error("World disposed");
    return api;
  }
  return {
    addBox(x, y, z, halfExtent = 0.5) {
      if (![x, y, z].every(v => Number.isFinite(v) && Math.abs(v) <= 1e6) ||
          !Number.isFinite(halfExtent) || halfExtent < 0.001 || halfExtent > 1000) {
        throw new RangeError("Invalid box dimensions or coordinates");
      }
      const id = active().box(x, y, z, halfExtent);
      if (id < 0) throw new Error("Cannot create box");
      return {
        position() {
          return [0, 1, 2].map(axis => active().coordinate(id, axis));
        },
      };
    },
    step(dt = 1 / 120) {
      if (!Number.isFinite(dt) || dt < 1e-6 || dt > 0.1) throw new RangeError("Invalid time step");
      if (!active().step(dt)) throw new Error("Simulation failed");
    },
    dispose() {
      api?.close();
      api = undefined;
    },
  };
}
