#!/usr/bin/env bash
# Capture m3.material.io into $1 (default ./m3-site-capture). Needs nix.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
B=$(nix build --no-link --print-out-paths nixpkgs#playwright-driver.browsers | tail -1)
PLAYWRIGHT_BROWSERS_PATH=$B PLAYWRIGHT_SKIP_VALIDATE_HOST_REQUIREMENTS=true \
  nix-shell -p 'python3.withPackages(p:[p.playwright])' --run "python3 '$here/crawl.py' '${1:-m3-site-capture}' ${2:-4}"
