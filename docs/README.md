# PhysX WASM documentation

From this directory, use Node 24 or 26 and run `npm ci`, then `npm run dev`.
Run `npm run lint`, `npm test` and `npm run build` before publishing. `npm run preview`
serves the production build locally. Deploy this directory as the Vercel project root.

The application uses Ludic Canvas for layout, text, input and graphics. Inter
and IBM Plex Mono atlases are generated at build time from pinned Fontsource
packages. Their licenses ship alongside the site.

## Parallel pallet drop

Open `/#example`. Compare identical batches of two independent CPU simulations;
the WASI host loads the public npm binary only on demand. Each worker owns one
world and draws it with OffscreenCanvas if possible. The host reads each position
buffer after the corresponding reply and before requesting the next step. Without
cross-origin isolation, snapshots are copied. Machines reporting fewer than three
logical processors or under 4 GB device memory get serial playback. A worker
startup failure, quota or timeout terminates the pool and retries locally.

For the browser matrix, build the site and run `npm run preview` in a second
terminal, then `npm run smoke`. Override `CHROME_PATH` if Chrome isn't installed at
`/usr/bin/google-chrome`. Pass a deployment URL with `npm run smoke -- https://example.org/`.
The checks simulate API restrictions in Chromium; they are not device benchmarks.

Research: [Makoviychuk et al., Isaac Gym (2021)](https://arxiv.org/abs/2108.10470).
The placement task is illustrative, not a reproduction of the authors' experiments.
