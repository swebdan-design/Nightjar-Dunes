#!/bin/sh
# Builds nightjar-dunes.nds with the BlocksDS toolkit in Docker. No other set-up needed.
cd "$(dirname "$0")" && node tools/bake.js && exec docker run --rm -v "$PWD:/work" -w /work skylyrac/blocksds:slim-latest make "$@"
