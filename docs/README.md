# PhysX WASM documentation

From this directory, use Node 24 or 26 and run `npm ci`, then `npm run dev`.
Run `npm run lint`, `npm test` and `npm run build` before publishing. `npm run preview`
serves the production build locally. Deploy this directory as the Vercel project root.

The application uses Ludic Canvas for layout, text, input and graphics. Inter
and IBM Plex Mono atlases are generated at build time from pinned Fontsource
packages. Their licenses ship alongside the site.
