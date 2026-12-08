# Deploy DFUk on Vercel

DFUk is a static Vite site. It needs no environment variables, database or backend.
Programming runs in the visitor's browser over Web Serial. Open the deployed
HTTPS URL directly in desktop Chrome or Edge rather than an embedded preview.

## Deploy from this repository

Commit and push the project, including `public/firmware/` and the firmware source.
Import the repository into Vercel with these settings:

| Setting | Value |
| --- | --- |
| Root directory | `projects/DFUk` |
| Framework preset | Vite |
| Node.js version | 24.x |
| Install command | `npm ci` |
| Build command | `npm run build` |
| Output directory | `dist` |
| Environment variables | None |

`vercel.json` configures the framework, commands and output directory.
`package.json` pins the Node major version. All required files are inside this
root directory; access to files outside it is unnecessary.

The cloud build verifies firmware source fingerprints and binary hashes before
building the web app. It does not compile ESP-IDF or require Docker or Python.
After firmware changes, run `npm run firmware:build` locally and commit the
updated source and firmware assets together.

## Deploy the ZIP as a standalone project

Run `npm run package:vercel` locally to generate `artifacts/DFUk-vercel.zip` and
its SHA-256 checksum. Packaging requires Python 3. Extract the ZIP; its `DFUk`
folder is a self-contained project with the app, lockfile, compiled firmware,
firmware source, tests and documentation. Dependencies, local credentials,
ESP-IDF build files and deployment links are excluded.

From the extracted folder:

```bash
cd DFUk
npx vercel
```

Follow the account/project prompts to create a preview deployment. After checking
it, deploy production with `npx vercel --prod`. Alternatively, put the extracted
contents in their own Git repository and import it into Vercel using root
directory `.` instead of `projects/DFUk`. Extract the ZIP before either route.

## Hosting behaviour

- Only `dist/` is served. Firmware source and scripts are build inputs, not public
  routes. Visitor documentation is already included under `public/`.
- `/firmware/*` uses `Cache-Control: no-store`, preventing stale manifests and
  binaries from being mixed. Vite's hashed assets retain normal Vercel caching.
- `Permissions-Policy: serial=(self)` allows Web Serial on the app's own origin.
  The browser still requires a user click and a device chooser.
- There is no catch-all SPA rewrite: navigation uses section anchors. Missing
  firmware downloads should return an error, not the homepage.

After deployment, check the homepage, `/firmware/manifest.json`,
`/firmware/dfuk-full.bin` and `/adapter.md`. Hardware validation limits remain as
documented in `validation.md`.

References: [Vite on Vercel](https://vercel.com/docs/frameworks/frontend/vite),
[project configuration](https://vercel.com/docs/project-configuration/vercel-json),
[Node versions](https://vercel.com/docs/functions/runtimes/node-js/node-js-versions).
