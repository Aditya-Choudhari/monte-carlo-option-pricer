#pragma once

#include <string>
#include <vector>

#include "black_scholes.h"
#include "monte_carlo.h"
#include "params_loader.h"

struct StrikeSweepRow {
    double strike;
    MCResult mc;
    BSResult bs;
};

struct VolSensitivityRow {
    double sigma;
    MCResult mc;
    BSResult bs;
    bool is_baseline;
};

struct ConvergenceRow {
    long num_sims;
    MCResult mc;
    double bs_price;
};

void write_summary_csv(const std::string& path,
                       double S, double K, double r, double sigma, double T,
                       const MCResult& mc, const BSResult& bs,
                       const std::string& type);

void write_market_inputs_csv(const std::string& path, const MarketParams& params);

void write_volatility_sensitivity_csv(const std::string& path,
                                      const std::vector<VolSensitivityRow>& rows);

void write_strike_sweep_csv(const std::string& path,
                            const std::vector<StrikeSweepRow>& rows);

void write_convergence_csv(const std::string& path,
                           const std::vector<ConvergenceRow>& rows);

void write_payoffs_csv(const std::string& path,
                       const std::vector<double>& payoffs);
