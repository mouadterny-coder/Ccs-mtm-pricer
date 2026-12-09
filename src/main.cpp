#include "ccs/curve_bootstrapper.hpp"
#include "ccs/input.hpp"
#include "ccs/report_writer.hpp"
#include "ccs/risk_engine.hpp"
#include "ccs/scenario_engine.hpp"
#include "ccs/swap_pricer.hpp"
#include <iostream>
#include <map>
#include <stdexcept>
int main(int argc, char** argv) {
    try {
        if (argc == 1 || std::string(argv[1]) == "--help") {
            std::cout << "ccs_pricer <validate-market|build-curves|price|risk|scenario> --market FILE "
                         "[--trade FILE] [--out DIR] [--scenario FILE] [--include-today true|false]\n";
            return argc == 1 ? 1 : 0;
        }
        std::string command = argv[1];
        std::map<std::string, std::string> a;
        for (int i = 2; i < argc; i += 2) {
            if (i + 1 >= argc)
                throw std::runtime_error("Missing argument value");
            std::string key = argv[i];
            if (key != "--market" && key != "--trade" && key != "--out" && key != "--include-today" &&
                key != "--scenario")
                throw std::runtime_error("Unknown argument " + key);
            if (!a.emplace(key, argv[i + 1]).second)
                throw std::runtime_error("Duplicate argument " + key);
        }
        auto m = ccs::MarketLoader::load(a.at("--market"));
        if (command == "validate-market") {
            std::cout << "Input checks passed; calibration not attempted.\n";
            return 0;
        }
        if (command != "build-curves" && command != "price" && command != "risk" && command != "scenario")
            throw std::runtime_error("Unknown command");
        auto r = ccs::CurveBootstrapper::build(m);
        auto out = ccs::Path(a.count("--out") ? a.at("--out") : "output");
        if (command == "build-curves") {
            ccs::ReportWriter::curves(m, r, out);
            std::cout << r.size() << " quotes calibrated\n";
            return 0;
        }
        auto t = ccs::TradeLoader::load(a.at("--trade"));
        if (t.legs.size() != 2 || t.legs[0].currency == t.legs[1].currency)
            throw std::runtime_error("Public pricer expects cross-currency trade");
        auto flag = a.count("--include-today") ? a.at("--include-today") : "false";
        if (flag != "true" && flag != "false")
            throw std::runtime_error("Invalid --include-today");
        bool inc = flag == "true";
        auto p = ccs::SwapPricer::price(t, m, inc);
        ccs::ReportWriter::valuation(t, m, p, r, out, inc);
        if (command == "risk")
            ccs::RiskEngine::run(t, m, out, inc);
        if (command == "scenario")
            ccs::ScenarioEngine::run(t, m, a.at("--scenario"), out, inc);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << '\n';
        return 2;
    }
}
