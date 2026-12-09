$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")
$exe = ".\build\Release\ccs_pricer.exe"
if (!(Test-Path $exe)) { $exe = ".\build\ccs_pricer.exe" }
& $exe price --market data/usd/market.json --trade trades/mtm_usd.json --out output/demo
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $exe price --market data/eur/market.json --trade trades/mtm_eur.json --out output/eur
exit $LASTEXITCODE
