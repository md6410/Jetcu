#!/bin/sh
# Builds the web station and tries it in Chromium with the simulated engine.
# Needs node, clang with wasm-ld and Playwright; "npm ci" in station/ once.
set -e
cd "$(dirname "$0")/../station"
npm run build
npm test -- "$@"
