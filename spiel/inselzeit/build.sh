#!/bin/sh
# Baut inselzeit.3dsx mit dem offiziellen devkitPro-Docker-Abbild.
set -e
cd "$(dirname "$0")"
python3 tools/gen_assets.py > /dev/null
docker run --rm -v "$PWD":/src -w /src devkitpro/devkitarm:latest make -j4 "$@"
