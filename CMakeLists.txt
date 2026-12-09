cmake_minimum_required(VERSION 3.16)
project(QuanteamCCS VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Boost REQUIRED)
include(CTest)
option(CCS_BUILD_PRICER "Build the CCS product library and CLI" ON)

add_library(ccs_curves
  src/curve.cpp
  src/curve_builder.cpp
  src/date.cpp
  src/day_count.cpp
  src/root_solver.cpp
)
add_library(Quanteam::Curves ALIAS ccs_curves)
target_compile_features(ccs_curves PUBLIC cxx_std_17)
target_include_directories(ccs_curves PUBLIC include ${Boost_INCLUDE_DIRS})
if(MSVC)
  target_compile_options(ccs_curves PRIVATE /W4)
else()
  target_compile_options(ccs_curves PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
  add_executable(curve_builder_test tests/curve_builder_test.cpp)
  target_link_libraries(curve_builder_test PRIVATE Quanteam::Curves)
  add_test(NAME curve_builder COMMAND curve_builder_test)
endif()

if(CCS_BUILD_PRICER)
  option(CCS_QUANTLIB "Enable optional QuantLib calendar adapter" OFF)
  add_library(ccs
    src/calendar.cpp
    src/calibration_instrument.cpp
    src/cashflow_builder.cpp
    src/coupon_calculator.cpp
    src/curve_bootstrapper.cpp
    src/fair_quote.cpp
    src/fixing_history.cpp
    src/fixing_resolver.cpp
    src/input_parsing.cpp
    src/json.cpp
    src/market.cpp
    src/market_loader.cpp
    src/notional_schedule.cpp
    src/quote_units.cpp
    src/report_file.cpp
    src/report_writer.cpp
    src/risk_engine.cpp
    src/scenario_engine.cpp
    src/schedule.cpp
    src/swap_pricer.cpp
    src/trade_loader.cpp
    src/trade_validator.cpp
  )
  target_link_libraries(ccs PUBLIC Quanteam::Curves)
  if(CCS_QUANTLIB)
    find_path(QL_INCLUDE ql/time/calendars/target.hpp REQUIRED)
    find_library(QL_LIBRARY NAMES QuantLib REQUIRED)
    target_include_directories(ccs PRIVATE ${QL_INCLUDE})
    target_link_libraries(ccs PUBLIC ${QL_LIBRARY})
    target_compile_definitions(ccs PRIVATE CCS_QUANTLIB)
  endif()
  if(MSVC)
    target_compile_options(ccs PRIVATE /W4)
  else()
    target_compile_options(ccs PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  add_executable(ccs_pricer src/main.cpp)
  target_link_libraries(ccs_pricer PRIVATE ccs)
  find_package(Python3 COMPONENTS Interpreter)
  if(BUILD_TESTING AND Python3_FOUND)
   add_test(NAME integration COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test.py $<TARGET_FILE:ccs_pricer> ${CMAKE_CURRENT_SOURCE_DIR})
  endif()
endif()
