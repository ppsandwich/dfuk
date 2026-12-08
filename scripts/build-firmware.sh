#!/usr/bin/env bash
set -euo pipefail
dfuk_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
if command -v idf.py >/dev/null 2>&1; then
  cd "$dfuk_root/firmware"
  idf.py build
else
  docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp/dfuk-build-home \
    -v "$dfuk_root:/project" -w /project/firmware espressif/idf:v5.5.2 idf.py build
fi
python3 "$dfuk_root/scripts/prepare_release.py"
