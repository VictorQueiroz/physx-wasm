# PhysX WASM

Run PhysX CPU simulations in a WASI Preview 1 WebAssembly reactor. The npm package includes the compiled module, a small Node ESM API and TypeScript declarations. No compiler or install script is required.

```sh
npm install github:VictorQueiroz/physx-wasm
```

```js
import { createWorld } from "@victorqueiroz/physx-wasm";

const world = await createWorld();
try {
  const body = world.addBox(0, 10, 0);
  for (let i = 0; i < 120; i++) world.step();
  console.log(body.position());
} finally {
  world.dispose();
}
```

Each world owns an isolated reactor with a floor at y = 0 and gravity of −9.81 m/s².
Boxes take center coordinates in meters and an optional half extent (default 0.5).
Step in seconds (default 1/120, range 0.000001–0.1). Dispose invalidates all body handles.
Use the latest Node.js LTS (`nvm install`); Node 22 and 24 remain compatibility targets; Node may warn about experimental WASI support.
The JavaScript surface is not a binding for the full C++ SDK. The raw module is exported
as `@victorqueiroz/physx-wasm/physx-wasm.wasm` for hosts providing WASI Preview 1.
The packaged build dispatches tasks inline and does not include GPU or debugger support.

## Verification

Run `npm test` in a POSIX shell. This packs and installs a tarball offline in a temporary
consumer, then calls the installed reactor's `verify()` suite and exercises the public API.
It covers falling bodies, continuous contact, scene queries, mesh cooking, sparse BVH
queries, character control, actor churn and scene teardown, plus isolation and disposal.
These are the port tests, not the separate upstream tooling, visualization or GPU suites.

## Build from source

Install Git, CMake 3.24+, Ninja and WASI SDK 34.0. See the verification workflow for
the pinned Linux toolchain checksum. The build fetches the revision in PINNED and
applies the patches in order. Use a clean checkout when changing SDK revisions.

```sh
export PORT_WASI_SDK=/absolute/path/to/wasi-sdk
cmake -G Ninja -B build --toolchain cmake/wasm32-wasi.cmake
cmake --build build -j 4
cp build/physx-wasm.wasm .
npm test
```

Licensed under Apache-2.0. See LICENSE and NOTICE for attribution.
