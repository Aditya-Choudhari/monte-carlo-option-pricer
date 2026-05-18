#pragma once

#include <string>

struct MarketParams {
    std::string ticker = "SYNTHETIC";
    std::string date = "N/A";
    std::string data_source = "synthetic";
    std::string sigma_source = "default";
    std::string option_expiry = "N/A";
    double S = 100.0;
    double K = 100.0;
    double r = 0.05;
    double sigma = 0.20;
    double sigma_hist = -1.0;
    double sigma_vix = -1.0;
    double sigma_option = -1.0;
    double option_iv_strike = -1.0;
    double T = 1.0;
    long N = 1000000;
    long option_iv_rows = 0;
    bool loaded_from_file = false;
};

MarketParams load_params(const std::string& params_file);
