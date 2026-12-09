# Quanteam CCS | deterministic research pricer v1.0

A C++17, two-currency, single-collateral cross-currency swap research implementation. It includes FX-resettable and constant-notional trades, collateral-aware curve calibration, RFR/term/fixed coupons, valuation, bucketed risk, scenario P&L, synthetic market fixtures and a Python reference. **Not a production-approved model or current market data.**

## Quick start (Linux/macOS, from this directory)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 2
ctest --test-dir build -C Release --output-on-failure
./build/ccs_pricer price --market data/usd/market.json --trade trades/mtm_usd.json --out output/demo
```

Dependencies: C++17 compiler, CMake 3.16+, Boost headers (Gregorian and PropertyTree); Python 3 for tests and fixture generation. The tested core does **not** need QuantLib. Optional QuantLib calendar adapter (`-DCCS_QUANTLIB=ON`) requires a compatible QuantLib development installation; the verification run used the default file calendar backend. Install instructions and Windows commands are in `docs/02_User_Guide.md`.

Expected synthetic NPV (USD): approximately -285,360.00; EUR spread fair rate: +29.672773 bp. Independent reference: `reference/flat_reference.json`.

## Read in this order

- `docs/01_Quantitative_Methodology.md`: mathematical derivation, algorithms, limitations and validation.
- `docs/02_User_Guide.md`: installation, CLI, every input field, sample trades, market data, outputs and troubleshooting.
- `docs/03_CPP_Walkthrough.md`: C++ syntax, architecture and code walkthrough. The bundled PDF describes the original source layout.
- `results/validation.log`: recorded automated integration test output.
- `results/`: actual synthetic valuation outputs and scenario output.

`include/ccs/` contains the public component headers. Existing library clients can still include `ccs.hpp` and call the original functions. The CLI uses the component classes from `src/main.cpp`. The [source navigation map](docs/03_CPP_Walkthrough.md#14-source-navigation-map) locates the pricing, calibration and analytics components. `scripts/generate_demo.py` regenerates deliberately artificial flat-curve inputs. The fixture calendars contain weekends only; replace them with audited calendars before market use. Never mark synthetic data as approved data.

## Reuse the curve builder

`Quanteam::Curves` contains log-linear discount curves, date primitives and the sequential pillar solver. The CCS pricer uses this target through its market adapter, which converts OIS, IRS, CCS and FX quotes into calibration inputs and checks final repricing.

To use the library in another CMake project, add this checkout as a subdirectory and link the curve target.

```cmake
set(CCS_BUILD_PRICER OFF)
add_subdirectory(path/to/Quanteam_CCS quanteam-ccs)
target_link_libraries(your_target PRIVATE Quanteam::Curves)
```

Include `ccs/curve_builder.hpp` and set the curve's valuation date. Supply a direct discount factor or a model-minus-market residual for each pillar. The callback receives the trial curve and can capture external inputs such as an independently built discount curve. Keep callbacks read-only. The solver sorts the pillars by date and restores the original nodes if calibration fails.

```cpp
auto today = ccs::date("2026-01-02");
auto oneYear = ccs::date("2027-01-02");
auto twoYears = ccs::date("2028-01-02");
ccs::Curve curve{today, {}};
ccs::CurveBuilder::build(curve, {
    {"one-year-df", oneYear, 0.96},
    {"one-year-forward", twoYears, [=](const ccs::Curve& trial) {
        return trial.df(oneYear) / trial.df(twoYears) - 1.0 - 0.04;
    }},
});
```

The standalone target treats each curve as a sequence of individually bracketed pillars. The model callback defines product conventions and the caller orchestrates dependencies between curves.
