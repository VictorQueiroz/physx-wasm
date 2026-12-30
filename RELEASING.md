# Releasing @physx-wasm/core

Run `npm ci` and `npm run changeset` for a user-visible change. Commit the
generated Markdown file with the change. Documentation-only changes need none.

On main, [Release](.github/workflows/release.yml) runs the installed-package
matrix and checks that rebuilding the reactor reproduces the committed WASM.
With pending changesets it opens or updates **Release PhysX WASM**. Review the
changelog, version and lockfile, then merge that PR. After verification runs
again, Changesets publishes the unpublished version with npm provenance, tags
it and creates a GitHub release. Already published versions are skipped.
To retry, dispatch Release on main after checking the registry and Git tags.

## One-time setup

Enable **Allow GitHub Actions to create and approve pull requests** in the
repository's Actions settings. The version job creates PRs; it does not merge them.

For the first version only, an npm maintainer with 2FA and write access to
the physx-wasm organization must publish from a clean, verified checkout.
Check the package name, version and files before publishing:

```sh
npm login
npm whoami
npm test
npm publish --dry-run
npm publish --access public
```

Once the package exists, register the workflow using npm 11.15+:

```sh
npm trust github @physx-wasm/core --repo VictorQueiroz/physx-wasm --file release.yml --allow-publish
npm trust list @physx-wasm/core
```

No npm token is needed in GitHub. To verify the registry artifact, copy
`test.mjs` to an empty directory outside the repository, install the exact
published version there with `npm install --ignore-scripts @physx-wasm/core@0.1.0`
(substitute the released version), and run `node test.mjs`.
