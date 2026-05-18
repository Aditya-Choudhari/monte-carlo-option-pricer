#include "csv_writer.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace {

std::ofstream open_csv(const std::string& path) {
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file for writing: " + path);
    }
    file << std::fixed << std::setprecision(8);
    return file;
}

} // namespace

void write_summary_csv(const std::string& path,
                       double S, double K, double r, double sigma, double T,
                       const MCResult& mc, const BSResult& bs,
                       const std::string& type)
{
    auto file = open_csv(path);

    file << "section,key,value\n";
    file << "parameters,S," << S << "\n";
    file << "parameters,K," << K << "\n";
    file << "parameters,r," << r << "\n";
    file << "parameters,sigma," << sigma << "\n";
    file << "parameters,T," << T << "\n";
    file << "parameters,type," << type << "\n";
    file << "parameters,num_sims," << mc.num_sims << "\n";

    file << "monte_carlo,price," << mc.price << "\n";
    file << "monte_carlo,std_error," << mc.std_error << "\n";
    file << "monte_carlo,ci_lower," << mc.ci_lower << "\n";
    file << "monte_carlo,ci_upper," << mc.ci_upper << "\n";

    file << "black_scholes,price," << bs.price << "\n";
    file << "black_scholes,abs_diff," << std::abs(mc.price - bs.price) << "\n";
    file << "black_scholes,rel_diff_pct,"
         << std::abs(mc.price - bs.price) / bs.price * 100.0 << "\n";

    file << "greeks,delta," << bs.delta << "\n";
    file << "greeks,gamma," << bs.gamma << "\n";
    file << "greeks,vega," << bs.vega << "\n";
    file << "greeks,theta," << bs.theta << "\n";
    file << "greeks,rho," << bs.rho << "\n";
}

void write_market_inputs_csv(const std::string& path, const MarketParams& params)
{
    auto file = open_csv(path);

    file << "key,value\n";
    file << "ticker," << params.ticker << "\n";
    file << "date," << params.date << "\n";
    file << "data_source," << params.data_source << "\n";
    file << "sigma_source," << params.sigma_source << "\n";
    file << "option_expiry," << params.option_expiry << "\n";
    file << "option_iv_strike," << params.option_iv_strike << "\n";
    file << "option_iv_rows," << params.option_iv_rows << "\n";
    file << "S," << params.S << "\n";
    file << "K," << params.K << "\n";
    file << "r," << params.r << "\n";
    file << "sigma," << params.sigma << "\n";
    file << "sigma_hist," << params.sigma_hist << "\n";
    file << "sigma_vix," << params.sigma_vix << "\n";
    file << "sigma_option," << params.sigma_option << "\n";
    file << "T," << params.T << "\n";
    file << "N," << params.N << "\n";
}

void write_volatility_sensitivity_csv(const std::string& path,
                                      const std::vector<VolSensitivityRow>& rows)
{
    auto file = open_csv(path);

    file << "sigma,mc_price,bs_price,abs_diff,std_error,ci_lower,ci_upper,"
            "bs_vega,is_baseline\n";

    for (const auto& row : rows) {
        file << row.sigma << ","
             << row.mc.price << ","
             << row.bs.price << ","
             << std::abs(row.mc.price - row.bs.price) << ","
             << row.mc.std_error << ","
             << row.mc.ci_lower << ","
             << row.mc.ci_upper << ","
             << row.bs.vega << ","
             << (row.is_baseline ? "true" : "false") << "\n";
    }
}

void write_strike_sweep_csv(const std::string& path,
                            const std::vector<StrikeSweepRow>& rows)
{
    auto file = open_csv(path);

    file << "strike,mc_price,bs_price,abs_diff,std_error,ci_lower,ci_upper,"
            "ci_width,bs_delta,bs_gamma,bs_vega,bs_theta,bs_rho\n";

    for (const auto& row : rows) {
        file << row.strike << ","
             << row.mc.price << ","
             << row.bs.price << ","
             << std::abs(row.mc.price - row.bs.price) << ","
             << row.mc.std_error << ","
             << row.mc.ci_lower << ","
             << row.mc.ci_upper << ","
             << (row.mc.ci_upper - row.mc.ci_lower) << ","
             << row.bs.delta << ","
             << row.bs.gamma << ","
             << row.bs.vega << ","
             << row.bs.theta << ","
             << row.bs.rho << "\n";
    }
}

void write_convergence_csv(const std::string& path,
                           const std::vector<ConvergenceRow>& rows)
{
    auto file = open_csv(path);

    file << "num_sims,mc_price,bs_price,abs_diff,std_error,ci_lower,ci_upper\n";

    for (const auto& row : rows) {
        file << row.num_sims << ","
             << row.mc.price << ","
             << row.bs_price << ","
             << std::abs(row.mc.price - row.bs_price) << ","
             << row.mc.std_error << ","
             << row.mc.ci_lower << ","
             << row.mc.ci_upper << "\n";
    }
}

void write_payoffs_csv(const std::string& path,
                       const std::vector<double>& payoffs)
{
    auto file = open_csv(path);
    file << "sim_index,discounted_payoff\n";
    for (std::size_t i = 0; i < payoffs.size(); ++i) {
        file << i << "," << payoffs[i] << "\n";
    }
}
