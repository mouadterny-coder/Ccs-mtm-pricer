# 02 | Installation, inputs and operational user guide

**Quanteam CCS v1.0 — executable research implementation**

## 1. Installation and first run

Extract `Quanteam_CCS.zip` and open a terminal in its `Quanteam_CCS` directory. The application has no network requirements at runtime; samples are included. You need a C++17 compiler, CMake 3.16 or newer, Boost C++ headers, and Python 3 for test/fixture scripts. The main core uses Boost header-only components. QuantLib is optional for its calendar adapter; no QuantLib is needed for the demonstrated default build. A CMake generator can be Visual Studio, Ninja or Make. Do not copy a compiled Linux binary to Windows; build from source.

**Ubuntu/Debian Linux:**

```bash
sudo apt update
sudo apt install build-essential cmake libboost-dev python3
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 2
ctest --test-dir build -C Release --output-on-failure
```

**macOS with Homebrew:** install Apple's command-line tools if needed (`xcode-select --install`), then `brew install cmake boost python`. Run the same three CMake/CTest commands as Linux. If Boost is not discovered, pass `-DBOOST_ROOT=$(brew --prefix boost)` or the appropriate `-DCMAKE_PREFIX_PATH` for your installation.

**Windows:** install Visual Studio 2022 Build Tools with Desktop development with C++, CMake, Python 3 and vcpkg. In a Developer PowerShell, install Boost headers via vcpkg, e.g. `vcpkg install boost-date-time boost-property-tree --triplet x64-windows`. Replace `C:/vcpkg` below with the actual location. Alternatively configure Boost via `BOOST_ROOT`.

```powershell
cmake -S . -B build -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\ccs_pricer.exe --help
```

Linux/macOS command examples use `./build/ccs_pricer`; for Windows replace with `.\build\Release\ccs_pricer.exe` (or `.\build\ccs_pricer.exe` for single-config generators). Only the Linux default configuration was compiled and executed in the supplied environment. Windows/macOS and QuantLib instructions are proposed, not tested here. CMake finds Python if installed; if absent no test is registered, so make sure CTest actually reports one integration test rather than “No tests were found.”

**QuantLib optional:** install QuantLib development library using your platform package manager (e.g. Ubuntu package `libquantlib0-dev` if available) or build a pinned compatible source release. Configure a separate directory with `cmake -S . -B build-ql -DCCS_QUANTLIB=ON -DCMAKE_BUILD_TYPE=Release`, optionally passing `-DQL_INCLUDE=/path/to/include -DQL_LIBRARY=/path/to/libQuantLib.so`. The adapter uses `TARGET`, `US_SOFR`, `US_SETTLEMENT`, `UK_SETTLEMENT` and additional explicit holidays; all financial algorithms remain custom. The QuantLib US SOFR calendar enum requires a compatible library version. Do not assume it matches your exact fixing policy. This optional adapter has not been compiled here. Default FILE calendars work without it.

## 2. Command-line interface

Syntax: `ccs_pricer COMMAND --market FILE [--trade FILE] [--out DIR] [--include-today true|false] [--scenario FILE]`.

| Command | Required inputs | Function |
|---|---|---|
| `validate-market` | --market | Parse/validate schema and raw inputs, no bootstrap |
| `build-curves` | --market | Calibrate and export curves, quotes and forwards |
| `price` | --market --trade | Build market and value transaction, fair spreads/PV01 |
| `risk` | --market --trade | Price and compute all market quote buckets plus FX spot |
| `scenario` | --market --trade --scenario | Price base and combined shock |
| `--help` | None | Print help |

`--out` defaults to `output`. Use a separate output folder for each run; files with the same names are overwritten, and unrelated prior files are not cleaned. If a command errors midway, outputs may be partial; trust reports only if the command exits successfully. `--include-today` defaults to false, so payments on the valuation date are excluded. Set true only if the settlement policy treats them as outstanding. CLI argument values are separate tokens, not `--arg=value`. Quote paths containing spaces. Market file references (quotes/fixings/holidays/templates) resolve relative to the market JSON folder, not the working directory. Trade and output paths resolve from the current working directory or may be absolute. Exit 0 success; 2 error; 1 no arguments. The `validate-market` command checks inputs but does not guarantee a calibratable curve; use `build-curves` for that.

```bash
./build/ccs_pricer validate-market --market data/usd/market.json
./build/ccs_pricer build-curves --market data/usd/market.json --out output/curves
./build/ccs_pricer price --market data/usd/market.json --trade trades/mtm_usd.json --out output/demo
./build/ccs_pricer risk --market data/usd/market.json --trade trades/mtm_usd.json --out output/risk
./build/ccs_pricer scenario --market data/usd/market.json --trade trades/seasoned.json --scenario data/usd/stress.json --out output/stress
./build/ccs_pricer price --market data/eur/market.json --trade trades/mtm_eur.json --out output/eur
```

Shell and PowerShell wrappers in `scripts/` provide build/test/price shortcuts. The `risk` command is more expensive because it calibrates two full market copies per quote. It does not need Internet access. `python scripts/generate_demo.py` regenerates the synthetic sample files in the project (overwrites them), so keep real snapshots in other directories. `python tests/test.py build/ccs_pricer .` executes the integration suite directly; use the platform executable path. Use CTest normally. If editing any implementation, rebuild and rerun all tests.

## 3. Folder structure

| Folder / file | Purpose |
|---|---|
| CMakeLists.txt | Build targets, optional QuantLib, CTest registration |
| include/ccs/ and include/ccs.hpp | Component headers and the compatibility header for the original API |
| src/ | Separate implementations for scheduling, cash flows, valuation, calibration, risk and reporting |
| src/main.cpp | CLI command dispatcher and error handling |
| data/usd/, data/eur/ | Separate artificial USD/EUR collateral market snapshots with templates |
| trades/ | Sample trade definitions |
| scripts/ | Synthetic data generator, build/run wrappers |
| tests/test.py | Automated integration and analytical assertions |
| reference/flat_reference.json | Independently computed expected synthetic USD NPV and fair spread |
| results/ | Recorded successful sample reports and validation log |
| docs/ | Quantitative methodology, this guide and C++ syntax walkthrough |

## 4. Trade input contract

Open `trades/mtm_usd.json` in a text editor. Copy it before modifying. JSON requires quotes around string values, commas between items, no trailing commas/comments, lowercase true/false, decimal numerical rates. All dates must be YYYY-MM-DD. Two legs must have opposite interest directions. All supported currencies are within the market pair, and the trade collateral must match market collateral. Domestic same-currency templates are permitted only inside OIS/IRS calibration. Public `price` requires two different currencies. Required fields have no default. Optional fields below have implemented defaults; unknown field names are errors.

### Trade-level fields

| Key | Type/default | Meaning |
|---|---|---|
| `id` | string, required | Unique trade label (no commas/newlines) |
| `base`, `quote` | string, required | FX orientation: quote currency per base currency |
| `collateral` | string, required | Single cash CSA currency within pair |
| `reporting` | string, required | Reporting currency within pair |
| `start`, `end` | ISO dates, required | Contractual effective/maturity boundaries before adjustment |
| `legs` | array, 2 objects | Independently configured legs; order determines leg 0/1 |
| `fair_leg` | integer 0 | Preferred spread leg (both are reported) |
| `reset` | object, optional | FX-reset rules; omit for constant-notional swap |

No separate trade date is used by algorithms; capture agreed initial FX and explicit contractual start. Valuation date/time belongs to market snapshot. No settlement-status feed, trade fees, clean NPV, collateral remuneration spread, exotic options or trade lifecycle events such as partial terminations. Do not add unimplemented fields.

### Per-leg fields (part 1: economics)

| Key | Type/default | Meaning |
|---|---|---|
| `currency` | string, required | One currency in pair |
| `direction` | PAY or RECEIVE, required | Interest direction; principal signs derived |
| `type` | FIXED, RFR or TERM | Rate type (required) |
| `notional` | number, required | Nonnegative local principal; reference notional if other leg resets. Resetting input notional is ignored for actual FX-derived notional. |
| `fixed_rate` | number, 0 | Decimal fixed coupon rate; fixed only |
| `index` | string, empty | Fixing series identifier; required floating |
| `projection` | string, empty | Projection curve ID; required floating |
| `spread` | number, 0 | Contract spread in decimals (e.g. -0.0025 = -25 bp) |
| `gearing` | number, 1 | Floating index multiplier; fixed must be 1 |
| `initial_exchange` | boolean, true | Include initial principal payment |
| `intermediate_exchange` | boolean, true | Include reset/amortization difference payments |
| `final_exchange` | boolean, true | Include final principal repayment |
| `amortization` | array, optional | Each `{ "date": "YYYY-MM-DD", "notional": 8000000 }` sets new reference/nonreset principal. Must be adjusted business dates inside trade. For resetting trade only on reference leg and aligned with reset boundary. |

### Per-leg fields (part 2: conventions)

| Key | Type/default | Meaning |
|---|---|---|
| `months` | integer, 3 | Coupon accrual/payment period months, 1 to 120 |
| `calendar` | string, required | Accrual calendar ID |
| `payment_calendar` | string, calendar | Coupon payment calendar |
| `fixing_calendar` | string, calendar | Benchmark observations calendar |
| `day_count` | ACT/360 | ACT/360, ACT/365F, 30E/360 (not RFR) |
| `index_day_count` | day_count | Term benchmark denominator; same day count required for RFR |
| `bdc` | MF | F Following, MF Modified Following, P Preceding, U Unadjusted |
| `stub` | SHORT_BACK | SHORT_BACK, LONG_BACK, SHORT_FRONT, LONG_FRONT |
| `eom` | false | Calendar end-of-month schedule anchor |
| `payment_lag` | integer, 0 | Following-adjusted accrual end plus business days |
| `fixing_lag` | integer, 0 | TERM fixing business days before original coupon start; RFR requires 0 |
| `index_months` | integer, 0 | TERM optional index tenor; zero forecasts actual original coupon interval |
| `lookback` | integer, 0 | RFR observation lookback business days |
| `observation_shift` | boolean, false | RFR shifted observation weight; requires lookback > 0 |
| `lockout` | integer, 0 | RFR final N daily observation intervals use last pre-lockout rate |
| `spread_inside` | boolean, false | RFR spread/gearing compounded inside daily factors; otherwise outside |

All lags nonnegative. For a valid RFR schedule, accrual subperiod start/end must be business days in fixing calendar; incompatible business calendars are rejected. Use fixing-specific calendars for daily weights and explicit settlement calendars for payments. Non-resetting principal uses payment calendar, Following, zero additional lag. No separate reset-stub convention beyond short final. Gross principal repayment/reissue is not modeled; net difference with one settlement date is used.

### Reset object fields

| Key | Type/default | Meaning |
|---|---|---|
| `currency` | NONE | NONE or one of pair currencies |
| `index` | string, required when resetting | Historical FX fixing ID with quote/base orientation |
| `calendar` | string, required when resetting | Reset effective/principal calendar |
| `fixing_calendar` | calendar | FX observation calendar |
| `value_calendar` | calendar | FX value-date calendar |
| `months` | integer, 3 | Reset schedule period |
| `bdc` | MF | Reset date adjustment |
| `eom` | false | Reset end-of-month anchor |
| `fixing_lag` | integer, 2 | Business days before reset effective date |
| `value_lag` | integer, 2 | Business days after fixing, forward delivery date |
| `payment_lag` | integer, 0 | Principal exchange settlement lag |
| `initial_method` | FX | FX uses fixing/forecast; EXPLICIT uses `initial_fx` at initial reset |
| `initial_fx` | number, 0 | Positive quote/base agreed FX required for EXPLICIT |

Set reset currency NONE to disable FX reset. The leg exchange flags still control principal cash flows. For EXPLICIT, the FX fixing/value-date fields on initial exchange are blank (agreed amount not an observation), but its reset FX is reported. For FX with a past required fixing, load the contractual benchmark, not current spot. If pricing a forward starting trade, make sure the future initial fixing value date is covered. Inversion is automatic for base-currency resetting. Never invert only some quotes or fixings.

## 5. Market input contract

A market directory is an internally consistent snapshot, not a list of arbitrary market observations. Start from `data/usd/market.json` or `data/eur/market.json`. Keep the schema intact; file names are configurable. To create a real snapshot, create a new directory, copy templates, use authorized quotes and fixings, and change date/metadata/conventions. Do not use the artificial sample as actual market data.

### `market.json` fields

| Key | Meaning |
|---|---|
| `valuation_date` | ISO valuation/NPV date |
| `cutoff_utc` | YYYY-MM-DDTHH:MM:SSZ; valuation-date UTC time |
| `base`, `quote` | FX orientation matching trade and all FX data |
| `collateral` | Single collateral in pair; build separate snapshot for different CSA |
| `quality` | SYNTHETIC or APPROVED; upstream quality attestation |
| `snapshot_id`, `source` | Nonempty human traceability IDs; no commas/newlines |
| `spot` | Positive market outright quote per base |
| `spot_date` | Actual market FX settlement date, at/after valuation |
| `pip_size` | Pair-specific pip increment (EUR/USD 0.0001) |
| `calendars` | Map calendar ID -> `{from,to,backend}` ISO coverage, backend FILE by default |
| `holidays_file` | Relative calendar holiday CSV path |
| `quotes_file` | Relative calibration quote CSV path |
| `quote_metadata_file` | Optional relative path for quote observation time, source, bid and ask |
| `fixings_file` | Relative fixing CSV path |
| `curve_order` | Array of ordered curve IDs; all quote targets must appear |

Identifiers for discount curves are `D.<cash currency>.<collateral currency>`. For USD CSA use D.USD.USD, D.EUR.EUR, D.EUR.USD. Term pseudo-curves have arbitrary names, convention `P.EUR.EURIBOR3M`, referenced in templates/trades. Do not assign two different curves to one ID. Build dependencies before dependents; e.g. domestic OIS before term IRS, then foreign collateral curve. The engine errors on missing dependencies, not a general graph scheduler. Include sufficient domestic maturities for all dependent curves. `curve_order` is explicit and quote rows can be in any order; each curve's pillars are sorted by actual last relevant date.

### `quotes.csv`

Header exactly:

```text
id,type,target,start,end,value,unit,template,leg
```

| Column | Meaning |
|---|---|
| id | Unique market instrument identifier |
| type | OIS, IRS, FX_ANCHOR, FX_SWAP, CCS, DF |
| target | Curve ID to calibrate |
| start/end | Explicit dates of the quoted instrument, not a tenor string |
| value | Finite raw quote in indicated unit |
| unit | DECIMAL, PERCENT, BPS for rates; PIPS or OUTRIGHT for FX_SWAP; PIPS for FX_ANCHOR; DECIMAL for DF |
| template | Relative JSON file for OIS, IRS, CCS; empty for FX or DF |
| leg | 0 or 1: fixed leg for OIS/IRS, basis leg for CCS; 0 for FX/DF |

Examples below are illustrative, not a full calibratable file:

```csv
id,type,target,start,end,value,unit,template,leg
EUR_OIS_1Y,OIS,D.EUR.EUR,2026-11-26,2027-11-26,2.2,PERCENT,ois_EUR.json,0
FX_TODAY_SPOT,FX_ANCHOR,D.EUR.USD,2026-11-26,2026-11-30,1.93,PIPS,,0
FX_3M,FX_SWAP,D.EUR.USD,2026-11-30,2027-02-26,42,PIPS,,0
CCS_5Y,CCS,D.EUR.USD,2026-11-30,2031-11-30,-25,BPS,ccs.json,0
```

OIS templates are domestic fixed/RFR trades with no principal exchanges; IRS domestic fixed/TERM with correct projection and OIS discount; CCS templates represent actual quoted market reset type, basis leg, CSA and benchmark conventions. The loader overrides template `start` and `end` with the row's dates. OIS/IRS quote leg must be FIXED. Set other spreads/rates according to quote specification; a fair fixed coupon excludes any separately entered spread. FX anchor requires today-to-spot points (spot minus same-day outright / pip). Source ON/TN aggregate from consistent near/far outright and settlement dates; independently calibrating each ON/TN quote is not supported. Standard FX swap starts at spot and ends at requested future value date. OUTRIGHT input means far outright, not points. Direct DF rows are allowed for externally sourced discount/pseudo-discount factors from valuation date. If using direct nodes, ensure they are approved for the CSA, projection and FX consistency; the engine cannot verify upstream curve calibration. Do not mix overlapping quote pillars (e.g. FX 1Y and CCS with same last relevant date). Extend curve coverage through final payments, not just trade maturity.

### `fixings.csv`

```csv
index,date,value,unit,published_utc
SOFR,2026-11-25,4.10,PERCENT,2026-11-26T13:00:00Z
ESTR,2026-11-25,2.20,PERCENT,2026-11-26T08:00:00Z
EURUSD,2026-11-25,1.08,OUTRIGHT,2026-11-25T16:00:00Z
```

Illustrative rates only. `index` must match trade/market template. Include every historical daily business-day fixing relevant to unpaid coupons, already-fixed term coupons and outstanding reset notionals, and any previous reset needed for an unsettled adjustment. Dates are observation dates, not publication dates. Use `OUTRIGHT` for FX (quote/base, positive), DECIMAL/PERCENT/BPS for rates. Same index/date may have multiple revisions with distinct UTC publication timestamps; latest available at cutoff wins. Missing historical observations error. Do not forward-fill unavailable observations or invent actual rates. Benchmark publications may be delayed; engine does not model a historical unpublished-day forward from the past. In that case obtain approved data/policy or extend the model.

### `holidays.csv`

```csv
calendar,date
EUR_FIX,2026-12-25
USD_FIX,2026-12-25
JOINT,2026-12-25
```

Define IDs and range in market JSON. FILE backend treats Saturday/Sunday plus listed holidays as nonbusiness; no other holidays implied. Construct joint settlement holidays as union of closed days. Separate accrual, rate fixing and payment calendars as confirmation specifies. Holiday file must cover full schedule and lookback range. Empty holiday file in demo is intentional and must not be used as live-market calendar. QuantLib adapter can handle named calendars with version-specific holidays; joint calendar remains explicit FILE union, or implement a proper QuantLib joint calendar in a later extension. No automatic official holiday download is included.

## 6. How to source real market data

Use an approved vendor or internal market data feed for same-timestamp mid/bid/ask data and exact quote conventions. The tool consumes mid quotes in flat CSV rows; keep raw bid/ask and original timestamps in your upstream archive and create a reviewed snapshot. Obtain benchmark fixing history from NY Fed (SOFR), ECB (€STR), licensed EURIBOR/other sources, contractual FX fixing administrator. Confirm market OIS conventions separately from CCS coupons, and quote basis sign, resetting leg and CSA. Retrieve FX spot and ON/TN/forward points for the exact pair orientation and settlement dates. Determine liquid short/long allocation; include all domestic/term curve maturities needed. Ensure every calibration instrument's template corresponds to the dealer quote; do not substitute quote tenors or spot date without checking. Compare calibrated curves and implied forwards with source. Mark APPROVED only after upstream freshness, bid/ask, outlier, currency and convention checks. File snapshots can be versioned in Git or internal storage; proprietary data should not be publicly committed. There is no Bloomberg/LSEG live connector or vendor entitlement in this package. The official historical fixing series do not alone determine OIS forward curves or cross-currency basis. Market providers' API formats differ; build a small adapter to this explicit schema.

## 7. Sample scenarios and trade cases

| Trade file | Market | Features |
|---|---|---|
| `mtm_usd.json` | data/usd | EUR receives -25 bp, USD resets, USD CSA, 5Y-like |
| `reverse_reset.json` | data/usd | EUR resets with reciprocal FX |
| `constant.json` | data/usd | No FX resets |
| `seasoned.json` | data/usd | Already started, agreed initial FX and historical resets, partially accrued RFR |
| `fixed_term.json` | data/usd | EUR term vs USD fixed; different payment/reset frequency |
| `amortizing.json` | data/usd | Reference notional falls to EUR 8m on reset boundary |
| `rfr_shift.json` | data/usd | Forward-start, observation shift, lookback, lockout, inside spread |
| `mtm_eur.json` | data/eur | EUR CSA, EUR resets |

To change a trade: copy JSON, adjust maturity and spread, ensure FX/interest projection curves cover all required dates. To switch basis, set old spread zero and new spread as the actual agreed rate (not simply its negative). To switch CSA, change trade collateral and select separately calibrated market folder. To switch rate type, select correct index and projection curve (TERM vs RFR) and adjust conventions, removing irrelevant fields. To test EUR reporting of USD collateral, set `reporting` to EUR while keeping collateral USD and same market. For another pair, supply a consistent pair, pip, calendar IDs, fixings, domestic and cross-currency curve templates; currency codes are generic but only EUR/USD cases are verified. The schema does not handle third currency conversion or collateral outside the pair.

Example `stress.json`:

```json
{
  "id": "EUR_UP_USD_RATE_UP_BASIS_DOWN",
  "spot_delta": 0.05,
  "quote_shocks": [
    {"quote_id": "USD_OIS_60M", "delta": 0.001, "unit": "DECIMAL"},
    {"quote_id": "CCS_60M", "delta": -10, "unit": "BPS"}
  ]
}
```

The units must equal the quote's raw unit. Spot delta is an absolute outright change, not a percentage. To apply 10% spot shock, calculate 0.10 × current spot first. All other quotes unchanged. Multiple unique quote shocks accepted. The engine preserves actual fixings and recompiles the full market, rather than shifting curve nodes without recalibration.

## 8. Outputs and interpretation

| File | Contents |
|---|---|
| `summary.txt` | Trade and snapshot metadata, dirty NPV in both currencies, reporting and local-currency PV per leg, booked and fair spreads, contractual spread PV01, signed linear spread annuity and fixed par rate where applicable |
| `quote_metadata.csv` | Optional observed quote provenance. Includes both observed mid and the calibration input so scenario bumps can be traced. |
| `cashflows.csv` | Leg index, local currency, event, KNOWN/FORECAST, accrual and payment dates, first rate/event fixing, notional fixing, FX value date, reset FX, notional, equivalent annualized rate, signed local amount, DF, reporting PV |
| `notional_resets.csv` | Outstanding resetting-leg principal payments including final; fixing, associated FX value date and notional |
| `curves.csv` | Calibrated node dates, DFs, continuous zero rates ACT/365F |
| `fx_forwards.csv` | Curve-pillar forwards at common covered dates (plus today and spot); quote per base |
| `calibration.csv` | Quote identifier/type/target, pillar, raw unit, market vs model quote, residual in raw unit |
| `risk.csv` | Bucket bump, base/up/down PV, central P&L, second difference, status |
| `scenario.csv` | Named scenario base PV, shocked PV, P&L; shocked reports under `shocked/` |

`KNOWN` means all relevant rate and notional inputs for that flow known. `FORECAST` includes partially observed coupons and exchanges with one future component. First-rate fixing is not the entire daily observation schedule; for a full audit reconstruct using calendar/lookback rules. `notional_resets.csv` shows outstanding principal events, not settled history; for current outstanding known notionals inspect coupon rows. Reset FX zero in non-resetting leg means not applicable. Blank date means not applicable or explicit agreed initial FX. NPV is dirty in reporting currency. Sum `pv_reporting` across flows to reconcile to summary. The expected synthetic reference NPV is -285,359.9960 USD; fair EUR basis +29.6727733 bp; rate/FX sample curves are artificial. A negative NPV is a liability under the configured pay/receive convention. Spread PV01 is signed P&L for increasing the contractual spread by 1 bp; unlike CCS quote risk, it does not recalibrate the market. Risk P&L uses reporting currency per stated bump; central P&L is not a derivative until divided by bump. `second_difference` is unscaled gamma numerator. `undefined` fair spread means zero annuity or a fair-root calculation failed; see trade state/diagnostics. Never replace undefined with zero. Calibration residual units differ: compare BPS with bp threshold, PIPS with pip threshold, DECIMAL with decimal rate threshold.

## 9. Troubleshooting

| Error | Likely cause / remedy |
|---|---|
| Could not find Boost | Install development headers; configure Boost path/CMake prefix |
| Could not find QuantLib | Use default OFF or install compatible QuantLib; optional adapter not required |
| Missing argument value / map::at | Use command syntax and required --market/--trade/--scenario |
| Unknown field | Correct exact field name; unimplemented feature cannot be silently enabled |
| Missing published historical fixing | Import actual observation and publication timestamp; verify index ID |
| Curve coverage exceeded | Extend approved calibrated curve or shorten test transaction; no extrapolation |
| Missing curve | Correct curve ID, order or dependencies; confirm CSA |
| Duplicate/non-increasing pillar | Select unique last-relevant dates, remove overlap under documented policy |
| Root not bracketed | Check quote sign/units, schedule, market regime, quote consistency and bracket |
| Collapsed adjusted schedule | Review stub, calendar, effective date and maturity |
| RFR subperiod must start/end on fixing-calendar business days | Align contractual rules or extend observation schedule implementation |
| Reference amortization must align | Use reset-boundary amortization or extend asynchronous principal logic |
| Trade CSA mismatch | Select matching market snapshot |
| Error after a risk bump | Check shocked curve consistency; do not trust partial report |

## 10. Reproducibility and release checklist

Record compiler/Boost/QuantLib versions and build options, exact trade file, full market folder, fixture version or vendor timestamp, CLI options and outputs. Keep fresh output paths per run and check exit status. Test against independent manual cash-flow schedules, curve nodes, par and off-market NPV, bucket bumps and currency conversion before relying on the output. Use authorized real market data and a reference pricing system with matching CSA, calendars, fixing histories, interpolation and conventions. No production validation is claimed. The package's recorded test log is evidence for the supplied synthetic configuration only. The optional QuantLib adapter, other pairs, real market calibration and production conventions remain unverified.


### Quote provenance and spread reporting

An optional `quote_metadata_file` may contain a subset of the calibration quotes. It uses the header `quote_id,observed_utc,source,bid,ask`. Quote IDs must match `quotes_file`, appear once and use the same raw unit as the quote. The quote value is the observed mid and must fall within the supplied bid/ask. Timestamps use the snapshot's UTC format and cannot exceed its cutoff. A scenario changes the calibration input and preserves the original observed bid, mid and ask. A snapshot without quote provenance produces a header-only provenance report.

`npv_dirty_<CCY>` reports the trade value in each currency using same-day FX. `leg*_pv_local` reports each leg in its cash-flow currency. Existing `npv_dirty` and `leg*_pv` fields use the selected reporting currency. `fair_spread_reference_leg` records the trade's preferred quotation leg, and each fair spread holds the other leg's contractual spread fixed.

A signed spread annuity measures the reporting-currency PV change per unit of decimal spread. Dividing it by 10,000 gives signed contractual spread PV01 for a linear coupon. When the spread enters inside the overnight compounding product, the annuity field is undefined and the PV01 field reports the finite +1 bp repricing. Market basis sensitivity comes from bumping market calibration quotes and rebuilding curves.
