#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
./build/ccs_pricer price --market data/usd/market.json --trade trades/mtm_usd.json --out output/demo
./build/ccs_pricer price --market data/eur/market.json --trade trades/mtm_eur.json --out output/eur
