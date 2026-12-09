# 03 | C++ syntax and source-code walkthrough

**Quanteam CCS v1.0 — a guide to reading and modifying the implementation**

This chapter assumes basic programming knowledge, but not prior C++ or QuantLib experience. Read the quantitative methodology first if terms such as basis, projection curve or notional reset are unfamiliar. Code excerpts below are shortened or lightly reformatted for explanation; the source files are authoritative.

## 1. Compilation, headers and the project structure

C++ is a compiled language. A `.cpp` translation unit is preprocessed (headers expanded), compiled into object code, then linked into a library or executable. `include/ccs/` exposes component types and classes. `include/ccs.hpp` preserves the original library interface. Implementation files live under `src/` alongside the CLI entry point in `main.cpp`. CMake builds the standalone `Quanteam::Curves` target and links the CCS product library against it. The executable links the CCS library. CTest runs a standalone curve test and a Python integration suite. Boost Gregorian supplies reliable date arithmetic and Boost PropertyTree parses JSON. The custom algorithms require no QuantLib at runtime. Optional QuantLib calendar support is controlled by a compile definition; a complete QuantLib curve/coupon implementation is not present.

```cpp
#pragma once
#include <map>
#include <string>
#include <vector>
#include <boost/date_time/gregorian/gregorian.hpp>
namespace ccs {
    using Date = boost::gregorian::date;
    // Financial types and function declarations.
}
```

`#pragma once` prevents repeated header processing. `#include` imports declarations. Angle brackets refer to standard/external include paths; quotes usually refer to project headers, e.g. `#include "ccs.hpp"`. `namespace ccs` groups the application's names and avoids collisions. `using Date = ...` aliases a verbose type, not a new date class. `std::` is the standard library namespace, `boost::` is the Boost namespace. The `::` operator qualifies a name in a namespace or type. In `Curve::df`, it identifies a member function defined outside the structure declaration.

## 2. Basic syntax through financial examples

```cpp
const double eurNotional = 10000000.0;
const double eurUsd = 1.10;
double usdNotional = eurNotional * eurUsd;
int direction = -1;
bool initialExchange = true;
std::string currency = "USD";
```

Every declaration specifies a type (or uses `auto` to infer it); a semicolon terminates most statements. `double` stores a floating-point number, `int` an integer, `bool` true/false and `std::string` text. Use floating-point amounts for valuation; never use integer division for day counts. `const` prevents subsequent modification. `=` assigns; `==` compares; `!=` is not equal; `&&` means logical AND, `||` OR, and `!` negates. `*`, `/`, `+`, `-` are arithmetic. C++ floating point is approximate, so compare numeric residuals with tolerances, not exact equality.

```cpp
if (currency == "USD") {
    usdNotional = eurNotional * eurUsd;
} else {
    throw std::runtime_error("Unexpected currency");
}
```

Braces delimit scope; indentation is for humans but not semantics. `if` branches on a condition. Exceptions propagate failure to the outer `try`/`catch`. The project uses a small `require(condition, message)` function that throws `std::runtime_error` on invalid inputs. It is not the C `assert` macro: it remains active in Release builds. This is deliberate; a missing fixing must fail even in optimized builds.

## 3. Structures, methods and containers

A `struct` bundles related data and functions. Struct members are public by default (a `class` is private by default). The `Leg` structure carries contractual terms, not live market data. In-class default initializers define safe baseline values where the schema permits them; required fields are loaded explicitly.

```cpp
struct Curve {
    Date today;
    std::map<Date, double> logdf;
    double df(Date d) const;
};
```

`std::map<Key, Value>` is an ordered associative container. Here keys are dates and values are log discount factors. `std::vector<Leg>` holds the two legs in order; `std::set<Date>` stores unique holidays. `std::pair<std::string, Date>` is a composite key for the fixing repository. `std::map::at(key)` checks existence and throws if absent; `operator[]` inserts a default if absent and should only be used where mutation is intended (trial bootstrap node, insertion of fixing revision list). `find` and `count` inspect existence without insertion. `emplace` constructs an entry and returns an iterator/boolean pair; `.second` indicates whether insertion succeeded. A map iterator points to a key/value pair, so `it->first` is the key and `it->second` the value. `.` accesses object members, `->` accesses members via pointer or iterator. `begin()` and `end()` delimit a container; `end()` is one past the last item, never dereference it. `lower_bound(d)` returns the first node at or after d, `upper_bound(d)` the first strictly after d. This is essential for choosing the currently effective notional.

```cpp
for (const auto& l : trade.legs) {
    // Read a leg without copying it.
}
for (std::size_t i = 1; i < dates.size(); ++i) {
    Date start = dates[i - 1];
    Date end = dates[i];
}
```

The first is a range-based for loop. `auto` infers type, `&` binds a reference, `const` prevents changing the referenced leg. The second uses an integer index; `std::size_t` matches container size type. `++i` increments; `i-1` is the previous boundary. Starting from 1 avoids underflow. The vectors are indexed from zero. `std::sort` orders quotes by last relevant date; `std::stable_sort` orders cash flows by payment date and preserves same-date order. `std::prev`/`std::next` navigate ordered iterators. `std::max` and `std::min` choose bounds. The engine uses RAII: containers, paths and streams own their resources and clean them up automatically when scope ends. There are no manual `new`/`delete` allocations in the application.

## 4. Functions, parameters, references and exceptions

```cpp
Result price(const Trade& t, const Market& m, bool includeToday);
std::vector<Calibration> bootstrap(Market& m);
```

`price` returns a `Result` by value. `const Trade&` and `const Market&` are read-only references: they avoid copying large data and prevent accidental mutation. `Market&` is a mutable reference because calibration deliberately fills its curves. `bootstrap` returns quote diagnostics by value. The call site `auto r = ccs::bootstrap(m);` infers the vector type. `Market up = m;` makes a separate market copy for risk; mutations to `up.quotes` do not change the base market's vectors/maps. `bool includeToday` is passed by value. Default arguments appear in the header; definitions need not repeat them.

```cpp
try {
    auto market = ccs::loadMarket(path);
    auto calibration = ccs::bootstrap(market);
} catch (const std::exception& e) {
    std::cerr << "ERROR: " << e.what() << '\n';
}
```

`try` encloses operations that can throw; `catch` handles a matching exception; `what()` returns the diagnostic. `std::cerr` is error output; `std::cout` regular output. `<<` inserts values into streams. `\n` is newline. The CLI returns nonzero on error so scripts can fail rather than silently accepting partial results. Fair quote calculation is exceptional: an undefined fair quote is printed as `undefined`, not zero; a valid NPV may still exist when a spread annuity is zero.

## 5. JSON parsing and market normalization

`loadTrade` reads JSON into a Boost PropertyTree `Tree`. `get<T>("field")` requests a required typed value; the custom `opt<T>(tree, key, default)` distinguishes missing fields from invalid conversions. `keys` checks allowed keys and duplicates. A template function means the compiler instantiates the same function for types such as `double`, `bool`, `int` and `std::string`. `template<typename T, typename U>` declares generic type parameters. `get_value<T>()` converts a tree leaf to the requested type. PropertyTree is not a fully type-strict JSON schema engine (numeric strings may convert); upstream typed schema validation is recommended for production. Unknown fields and malformed conversions are rejected. JSON arrays become child nodes with empty keys; the loader explicitly checks array-shaped fields in important places. A `get_child_optional` result behaves as an optional value: `if (auto am = ... )` binds it and tests presence, `*am` dereferences the contained tree.

`loadMarket` reads snapshot metadata, calendars, holiday rows, publication-aware fixing rows, ordered curve IDs and quotes. CSV parser validates exact header and field count and uses `std::stod` with consumed-character count so that `25bad` cannot be read as 25. `std::isfinite` rejects infinities and NaNs. `normalized(value, unit, pip)` converts market raw units only at use points; quote objects keep raw value for audit/risk. `raw` reverses that conversion. Trade input spread is already decimal, not normalized twice. Dates are parsed and round-tripped to ISO. Timestamps require UTC `Z` and fixed field shape; lexical comparisons then have chronological meaning. `Market::observed` iterates revisions and keeps the latest publication before cutoff. It does not modify the fixing map.

## 6. Dates, calendars and schedules in code

`Calendar::business` checks range, explicit holiday set and weekends; optional compile-time branch calls a QuantLib calendar. `Calendar::adjust` moves to next/previous business day according to BDC; Modified Following falls back to preceding if next business day crosses month. `advance` steps calendar days one at a time and counts business days, positive or negative. `addMonths` adds Gregorian months with EOM logic. `schedule` generates boundaries from start or end, adjusts, checks strict ordering and returns a vector. `legDates` and `resetDates` call the generic schedule with different configuration. `yearFraction` computes the accrual fraction. `boost::gregorian::days` and `months` are duration types, so date plus days(2) differs from date plus months(2).

Conditional compilation syntax:

```cpp
#ifdef CCS_QUANTLIB
// Calls to QuantLib calendars are compiled only when enabled.
#endif
```

`#ifdef` is a preprocessor condition, not a runtime `if`. In CMake, `target_compile_definitions(ccs PRIVATE CCS_QUANTLIB)` activates that branch. Link library and include paths must be available. The default build does not compile this branch; therefore successful default tests do not validate QuantLib integration.

## 7. Curve interpolation: from equation to code

`Curve::df(d)` first checks today and maximum coverage. At a node it returns `exp(logdf)`. Otherwise find `hi = logdf.lower_bound(d)`, use the previous node or today's log-DF zero as lower bound, and interpolate by elapsed calendar days. This implements positive log-linear discount factors. The member function has trailing `const`, allowing calls on a read-only curve. `Market::curve` locates a curve by name and returns `const Curve&`. `Market::discount` constructs `D.<currency>.<collateral>`. `sameDay`, `fx` and `convert` derive FX from the same collateral-consistent discount curves. `Market::fx` returns quote per base; the direction is not guessed from strings.

```cpp
const auto& c = m.curve(l.projection);
double forward = (c.df(a) / c.df(b) - 1.0) / alpha;
```

This is a projection pseudo-DF ratio, not a discounting instruction. The curve ID on each leg determines which curve supplies `forward`. A term-index projection curve may differ from the leg's discount curve. No extrapolation is allowed. `std::exp`, `std::log`, `std::log1p`, `std::expm1`, `std::abs` come from `<cmath>`.

## 8. Coupons, fixings and lambdas

`coupon` returns an internal `Coupon` with amount, rate, whether all observations are known, and first fixing date. Fixed and TERM cases branch early. TERM resolves a historical fixing or computes a projection for original accrual/index tenor. RFR uses a full schedule of business dates, and for each observation determines shifted fixing date, interval weights and lockout index. It accumulates the log product. A telescopic fast path for wholly projected standard outside-spread RFR computes the ratio directly. The detailed methodology describes why that path is valid and when it is not.

```cpp
double r = FixingResolver::resolve(m, l.index, fixingDate,
    [&] { return projection(m, l, a, b); }, known);
```

`[&] { ... }` is a lambda expression: a small callable object that captures referenced variables by reference. `FixingResolver::resolve` receives a `const std::function<double()>& forecast`, which it calls only when an observation is not already known. Lazy forecasting avoids querying a past projection interval when a historical fixing should be used. `bool& known` is an output parameter that becomes false if a projection is used. For partly accrued coupon the flag remains false after the first unobserved date. Lambdas are used elsewhere for settlement inclusion, payment dates, constructing signed cash flows, root objectives and sorting. Capture lifetimes matter: here lambdas are used immediately while referenced locals remain alive. Do not store a reference-capturing lambda for later use after its scope ends.

## 9. Notional and cash-flow generation

`Nom` is an internal record of effective notional, known flag, fixing date, FX value date and observed/projected FX. `notionals` constructs an ordered map of notional events. For a constant leg it inserts initial principal and scheduled amortization. For a resetting leg, it gets reference principal by date, resolves FX at contractual fixing date, chooses multiplication or division by orientation and stores the resulting principal. It avoids requesting irrelevant settled historical resets by starting with the last notional needed for outstanding coupon/principal cash flows. The engine still requires the prior notional for an unsettled reset difference.

`price` validates the trade and loops through both legs. It creates an `add` lambda that filters past settlements, applies direction, obtains the collateral discount factor and converts to reporting currency. It emits initial exchange, changes, final exchange and coupons. Coupons are split at notional boundaries and settled at original coupon payment date. The map's `upper_bound(a)` followed by decrement finds the latest event effective on or before accrual a. Each `Flow` includes trace fields. Finally stable-sort by payment date and return the `Result`. Pay attention to the difference between raw positive coupon amount and signed amount after `direction`.

Pseudocode of the implemented flow:

```text
for each leg:
    construct schedule and relevant notional events
    if outstanding initial: amount = -direction * N0
    for each notional change: amount = -direction * deltaN
    if outstanding final: amount = direction * lastN
    for each unpaid coupon:
        split at notional changes
        calculate coupon under each subperiod notional
        sign, discount, convert and accumulate
return result with all outstanding flows
```

## 10. Calibration and solving

Each `CalibrationInstrument` loads its template, sets the quote dates, validates the instrument and computes its pillar once per curve build. Its `modelQuote` returns a direct discount factor, FX points, an FX outright, or a fair swap quote. `CurveBootstrapper` processes `curve_order` and sorts instrument indices by pillar. The root objective updates the trial log discount factor in a working market. The builder commits the calibrated curves only after the final repricing passes for every instrument.

`bisect` accepts a callable `std::function<double(double)>`. It evaluates residual at both endpoints, requires a sign-changing bracket, and halves until tolerance. No derivative or optimization library needed. `fair` makes a copy of the trade so contractual terms in the original remain unchanged, then changes one leg's spread or fixed rate. For linear case it calculates annuity by 1 bp slope; nonlinear inside compounding invokes the root solver. Curves remain fixed throughout fair calculation. In calibration, this fair quote is itself a function of a candidate curve node. In production, consider a direct analytical signed annuity from flow attributes, derivative-based calibration, robust adaptive bracketing and caching of schedule templates. Do not optimize before regression tests pass.

## 11. Reports, CLI and risk

`outputs` creates an output directory and writes CSV/text streams at 15 significant digits using `std::setprecision(15)`. `std::filesystem::path` (aliased `Path`) uses `/` to concatenate path segments; it is not numeric division in that context (operator overloading). The helper `file` returns an `std::ofstream`; RAII closes files when scope ends. `curvesOutput` exports each node and calibration residual and FX forwards up to common coverage. `summary` reports NPV and fair quotes. Files are ordinary CSV suitable for Excel or pandas; no Excel dependency. `risk` copies the market twice per quote, changes raw value, bootstraps both and prices with unchanged trade, then stores central P&L and second difference. `scenario` validates named shocks and applies them to a copy. No historic fixing is overwritten.

`main(int argc, char** argv)` receives command-line arguments. `argc` counts tokens including executable; `argv` is an array of C-string pointers. `std::string(argv[1])` converts the first command token to a C++ string. The CLI parses `--key value` pairs into a map, rejects duplicate/unknown flags and dispatches by command. `return 0` is success and `return 2` means error. `catch` displays an error. The main function is the orchestration layer; pricing equations belong to the library.

## 12. Build and testing syntax

`CMakeLists.txt` declares project, C++ standard, Boost lookup, library, executable and tests. `target_include_directories` tells the compiler where to find headers; `target_link_libraries` connects compiled targets. `PUBLIC` exposes dependency paths to users of library; `PRIVATE` applies only to that target. `option(CCS_QUANTLIB ... OFF)` controls optional backend. `find_package(Python3 COMPONENTS Interpreter)` discovers Python for testing. CTest runs `tests/test.py` with executable and source root, so test data paths do not depend on current working directory. The Python generator uses only the standard library; it creates independent flat-curve expectations and market inputs. The tests launch the actual executable and compare its output files rather than duplicate a call into the C++ library.

## 13. Suggested learning sequence and extension exercises

1. Compile and run `price` with the reference trade; inspect initial and final exchanges and check sign convention by hand.
2. Read `ccs.hpp`, then trace `main` → `loadMarket` → `bootstrap` → `loadTrade` → `price` → `outputs`.
3. Change EUR spread by one bp, run again and compare P&L with `spread_pv01_leg0`. Reverse pay/receive; run test and observe sign reversal.
4. Read `Curve::df`, reproduce one interpolation with a calculator, and compare `fx_forwards.csv` with the spot-adjusted parity formula.
5. Trace `notionals` and `coupon` on the seasoned trade, find known EUR/USD fixing and check the coupon's notional after a scenario bump.
6. Modify a sample payment lag or calendar in a copied snapshot; predict whether it changes pillar or cashflow date, and verify. Do not use synthetic quotes as live data.
7. Add a new day-count method, with analytical edge tests and strict schema; or separate calendar date engine into its own compilation unit. Rebuild and run CTest each time.
8. Implement a QuantLib adapter that compares native OIS and CCS helper outputs against the custom curves. Confirm helper signature and exact convention coverage in the pinned release. Add independent reference comparisons and tests before replacing custom code.

## 14. Source navigation map

| Component | Responsibilities | Implementation |
|---|---|---|
| `MarketLoader`, `TradeLoader`, `TradeValidator` | Read snapshot and trade inputs and validate supported terms | `src/market_loader.cpp`, `src/trade_loader.cpp`, `src/trade_validator.cpp` |
| `Calendar`, `Schedule`, day count | Adjust dates, build accrual and reset schedules, calculate year fractions | `src/calendar.cpp`, `src/schedule.cpp`, `src/day_count.cpp` |
| `Curve`, `Market`, `FixingResolver` | Interpolate discount factors, compute FX forwards and resolve published observations | `src/curve.cpp`, `src/market.cpp`, `src/fixing_history.cpp`, `src/fixing_resolver.cpp` |
| `CouponCalculator`, `NotionalSchedule` | Calculate fixed, term and overnight coupons and effective FX-reset notionals | `src/coupon_calculator.cpp`, `src/notional_schedule.cpp` |
| `CashflowBuilder`, `SwapPricer` | Build outstanding exchanges and coupons, discount them and convert to reporting currency | `src/cashflow_builder.cpp`, `src/swap_pricer.cpp` |
| `FairQuoteSolver`, `RootSolver` | Solve one contractual par spread or rate with fixed curves | `src/fair_quote.cpp`, `src/root_solver.cpp` |
| `CurveBuilder` | Solve ordered discount-factor pillars using direct factors or caller-supplied residuals | `include/ccs/curve_builder.hpp`, `src/curve_builder.cpp` |
| `CalibrationInstrument`, `CurveBootstrapper` | Determine quote pillars, calibrate curves and verify residuals before committing them | `src/calibration_instrument.cpp`, `src/curve_bootstrapper.cpp` |
| `RiskEngine`, `ScenarioEngine`, `ReportWriter` | Recalibrate shocked snapshots and write valuation, risk and scenario reports | `src/risk_engine.cpp`, `src/scenario_engine.cpp`, `src/report_writer.cpp` |

## 15. Coverage of the shared MtM CCS discussion

| Topic | Where it is handled |
|---|---|
| Two-currency payoff, configurable reset leg and all principal exchanges | `NotionalSchedule` and `CashflowBuilder` |
| Term coupons, realized and projected daily overnight compounding, and contractual observation conventions | `CouponCalculator`, `FixingResolver` and `Schedule` |
| CSA-aware discounting, spot and forwards, and reporting-currency conversion | `Market` and `SwapPricer` |
| OIS, IRS, FX and CCS quote fitting and input/model residuals | `CurveBootstrapper`, `CalibrationInstrument` and the independent `Quanteam::Curves` target |
| Local and reporting PV, booked and fair spreads, linear spread annuity and contractual PV01 | `FairQuoteSolver` and `ReportWriter` |
| Quote time, source and bid/ask provenance | Optional market quote metadata file and `quote_metadata.csv` |
| Spot, rate and market basis quote risk | `RiskEngine` recalibrates the market for each up and down quote bump |

The shared discussion illustrates a QuantLib-native implementation and term-curve quotes from FRAs and futures. This project uses a custom deterministic pricing and calibration engine with an optional QuantLib calendar adapter. The term-curve adapter supports IRS and direct curve nodes. Adding FRAs or futures requires the relevant instrument and settlement conventions. The report provides dirty PV. Clean PV depends on a defined accrued-interest adjustment for the trade and its reporting convention.
