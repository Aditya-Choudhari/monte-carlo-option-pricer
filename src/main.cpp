#include "black_scholes.h"
#include "csv_writer.h"
#include "monte_carlo.h"
#include "params_loader.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

void separator(char c = '-', int width = 72) {
    std::cout << std::string(width, c) << "\n";
}

void section(const std::string& title) {
    separator('=');
    std::cout << "  " << title << "\n";
    separator('=');
}

std::string default_params_path() {
    if (std::filesystem::exists("data/market_params.txt")) {
        return "data/market_params.txt";
    }
    return "market_params.txt";
}

std::string choose_params_path(int argc, char* argv[]) {
    if (argc > 1) {
        return argv[1];
    }
    return default_params_path();
}

std::vector<double> build_vol_grid(double sigma) {
    std::vector<double> values;
    const double start = std::max(0.02, sigma - 0.10);
    const double end = sigma + 0.10;

    for (double v = start; v <= end + 1e-9; v += 0.02) {
        values.push_back(v);
    }

    bool has_baseline = false;
    for (double v : values) {
        if (std::abs(v - sigma) < 0.005) {
            has_baseline = true;
            break;
        }
    }
    if (!has_baseline) {
        values.push_back(sigma);
    }

    std::sort(values.begin(), values.end());
    return values;
}

} // namespace

int main(int argc, char* argv[])
{
    std::cout << std::fixed << std::setprecision(6);

    const std::string params_path = choose_params_path(argc, argv);
    const MarketParams mp = load_params(params_path);

    const double S = mp.S;
    const double K = mp.K;
    const double r = mp.r;
    const double sigma = mp.sigma;
    const double T = mp.T;
    const long N = mp.N;

    std::filesystem::create_directories("results");
    write_market_inputs_csv("results/market_inputs.csv", mp);

    separator('=');
    std::cout << "   Live Monte Carlo Option Pricer | Black-Scholes Model\n";
    separator('=');

    std::cout << "\n  Market Data  : "
              << (mp.loaded_from_file ? "From parameter file" : "Synthetic defaults")
              << "\n";
    std::cout << "  Params file  : " << params_path << "\n";
    std::cout << "  Ticker       : " << mp.ticker << "\n";
    std::cout << "  As-of date   : " << mp.date << "\n\n";

    std::cout << "  Parameters\n";
    std::cout << "    Spot S       = $" << S << "\n";
    std::cout << "    Strike K     = $" << K << "\n";
    std::cout << "    Rate r       =  " << r * 100.0 << "%\n";
    std::cout << "    Sigma        =  " << sigma * 100.0 << "%";
    std::cout << "  | source = " << mp.sigma_source;
    if (mp.sigma_option > 0.0) {
        std::cout << "  | option-chain = " << mp.sigma_option * 100.0 << "%";
    }
    if (mp.sigma_vix > 0.0) {
        std::cout << "  | VIX = " << mp.sigma_vix * 100.0 << "%";
    }
    if (mp.sigma_hist > 0.0) {
        std::cout << "  | hist = " << mp.sigma_hist * 100.0 << "%";
    }
    std::cout << "\n";
    if (mp.option_expiry != "N/A") {
        std::cout << "    Option exp   =  " << mp.option_expiry;
        if (mp.option_iv_strike > 0.0) {
            std::cout << "  | IV strike ~= $" << mp.option_iv_strike;
        }
        if (mp.option_iv_rows > 0) {
            std::cout << "  | rows = " << mp.option_iv_rows;
        }
        std::cout << "\n";
    }
    std::cout << "    Expiry T     =  " << T << " year(s)\n";
    std::cout << "    Simulations  =  " << N << "\n\n";

    section("BASE CASE");

    for (const std::string& option_type : {"call", "put"}) {
        const MCResult mc = monte_carlo_price(S, K, r, sigma, T, N, option_type);
        const BSResult bs = black_scholes(S, K, r, sigma, T, option_type);

        std::cout << "\n  [" << option_type << "]\n";
        std::cout << "    MC price     : $" << mc.price << "\n";
        std::cout << "    BS price     : $" << bs.price << "\n";
        std::cout << "    Abs diff     :  " << std::abs(mc.price - bs.price) << "\n";
        std::cout << "    Std error    :  " << mc.std_error << "\n";
        std::cout << "    95% CI       : [$" << mc.ci_lower << ", $" << mc.ci_upper << "]\n";
    }

    const BSResult call_bs = black_scholes(S, K, r, sigma, T, "call");
    std::cout << "\n  [Black-Scholes Greeks - call]\n";
    std::cout << "    Delta        : " << call_bs.delta << "\n";
    std::cout << "    Gamma        : " << call_bs.gamma << "\n";
    std::cout << "    Vega         : " << call_bs.vega << " per 1.00 sigma\n";
    std::cout << "    Theta        : " << call_bs.theta << " per day\n";
    std::cout << "    Rho          : " << call_bs.rho << " per 1.00 rate\n";

    {
        const MCResult mc = monte_carlo_price(S, K, r, sigma, T, N, "call");
        write_summary_csv("results/base_case.csv", S, K, r, sigma, T, mc, call_bs, "call");
    }

    section("VOLATILITY SENSITIVITY [ATM Call, N=100,000]");

    std::cout << "\n"
              << std::setw(12) << "Sigma %"
              << std::setw(14) << "MC Price"
              << std::setw(14) << "BS Price"
              << std::setw(14) << "BS Vega"
              << std::setw(12) << "Std Err"
              << "\n";
    separator();

    std::vector<VolSensitivityRow> vol_rows;
    for (double v : build_vol_grid(sigma)) {
        const MCResult mc = monte_carlo_price(S, K, r, v, T, 100000, "call");
        const BSResult bs = black_scholes(S, K, r, v, T, "call");
        const bool is_baseline = std::abs(v - sigma) < 0.005;

        std::cout << std::setw(12) << std::setprecision(2) << v * 100.0
                  << std::setw(14) << std::setprecision(6) << mc.price
                  << std::setw(14) << bs.price
                  << std::setw(14) << bs.vega
                  << std::setw(12) << mc.std_error
                  << (is_baseline ? "  baseline" : "")
                  << "\n";

        vol_rows.push_back({v, mc, bs, is_baseline});
    }
    write_volatility_sensitivity_csv("results/volatility_sensitivity.csv", vol_rows);

    section("STRIKE SWEEP [Call, N=100,000]");

    std::cout << "\n"
              << std::setw(12) << "Strike"
              << std::setw(12) << "Mny %"
              << std::setw(14) << "MC Price"
              << std::setw(14) << "BS Price"
              << std::setw(12) << "Abs Diff"
              << std::setw(12) << "CI Width"
              << "\n";
    separator();

    std::vector<StrikeSweepRow> strike_rows;
    for (double m = 0.70; m <= 1.3001; m += 0.05) {
        const double strike = std::round(S * m * 100.0) / 100.0;
        const MCResult mc = monte_carlo_price(S, strike, r, sigma, T, 100000, "call");
        const BSResult bs = black_scholes(S, strike, r, sigma, T, "call");
        const bool is_atm = std::abs(strike / S - 1.0) < 0.026;

        std::cout << std::setw(12) << std::setprecision(2) << strike
                  << std::setw(11) << strike / S * 100.0 << "%"
                  << std::setw(14) << std::setprecision(6) << mc.price
                  << std::setw(14) << bs.price
                  << std::setw(12) << std::abs(mc.price - bs.price)
                  << std::setw(12) << (mc.ci_upper - mc.ci_lower)
                  << (is_atm ? "  ATM" : "")
                  << "\n";

        strike_rows.push_back({strike, mc, bs});
    }
    write_strike_sweep_csv("results/strike_sweep.csv", strike_rows);

    section("CONVERGENCE [ATM Call]");

    const std::vector<long> sim_counts = {
        1000, 5000, 10000, 50000, 100000, 500000, 1000000
    };

    std::cout << "\n"
              << std::setw(14) << "Num Sims"
              << std::setw(14) << "MC Price"
              << std::setw(14) << "BS Price"
              << std::setw(12) << "Abs Diff"
              << std::setw(12) << "Std Err"
              << "\n";
    separator();

    std::vector<ConvergenceRow> convergence_rows;
    for (long n : sim_counts) {
        const MCResult mc = monte_carlo_price(S, K, r, sigma, T, n, "call");

        std::cout << std::setw(14) << n
                  << std::setw(14) << mc.price
                  << std::setw(14) << call_bs.price
                  << std::setw(12) << std::abs(mc.price - call_bs.price)
                  << std::setw(12) << mc.std_error
                  << "\n";

        convergence_rows.push_back({n, mc, call_bs.price});
    }
    write_convergence_csv("results/convergence.csv", convergence_rows);

    const auto payoffs = simulate_payoffs(S, K, r, sigma, T, 10000, "call");
    write_payoffs_csv("results/payoffs_call.csv", payoffs);

    separator('=');
    std::cout << "  CSV results written to ./results/\n";
    std::cout << "    market_inputs.csv\n";
    std::cout << "    base_case.csv\n";
    std::cout << "    volatility_sensitivity.csv\n";
    std::cout << "    strike_sweep.csv\n";
    std::cout << "    convergence.csv\n";
    std::cout << "    payoffs_call.csv\n";
    separator('=');

    return 0;
}
