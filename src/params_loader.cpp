#include "params_loader.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

std::string trim(std::string value) {
    const auto not_space = [](unsigned char ch) { return !std::isspace(ch); };

    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
    return value;
}

void validate_or_throw(const MarketParams& p) {
    if (p.S <= 0.0) throw std::invalid_argument("S must be positive");
    if (p.K <= 0.0) throw std::invalid_argument("K must be positive");
    if (p.sigma <= 0.0) throw std::invalid_argument("sigma must be positive");
    if (p.T <= 0.0) throw std::invalid_argument("T must be positive");
    if (p.N < 2) throw std::invalid_argument("N must be at least 2");
}

} // namespace

MarketParams load_params(const std::string& params_file)
{
    MarketParams params;

    std::ifstream file(params_file);
    if (!file.is_open()) {
        std::cerr << "[params_loader] '" << params_file
                  << "' not found. Using synthetic defaults.\n\n";
        return params;
    }

    std::string line;
    int core_values = 0;

    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line.front() == '#') {
            continue;
        }

        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }

        const std::string key = trim(line.substr(0, eq));
        const std::string value = trim(line.substr(eq + 1));

        try {
            if (key == "ticker") {
                params.ticker = value;
            } else if (key == "date") {
                params.date = value;
            } else if (key == "data_source") {
                params.data_source = value;
            } else if (key == "sigma_source") {
                params.sigma_source = value;
            } else if (key == "option_expiry") {
                params.option_expiry = value;
            } else if (key == "S") {
                params.S = std::stod(value);
                ++core_values;
            } else if (key == "K") {
                params.K = std::stod(value);
                ++core_values;
            } else if (key == "r") {
                params.r = std::stod(value);
                ++core_values;
            } else if (key == "sigma") {
                params.sigma = std::stod(value);
                ++core_values;
            } else if (key == "T") {
                params.T = std::stod(value);
                ++core_values;
            } else if (key == "N") {
                params.N = std::stol(value);
                ++core_values;
            } else if (key == "sigma_hist" && value != "N/A") {
                params.sigma_hist = std::stod(value);
            } else if (key == "sigma_vix" && value != "N/A") {
                params.sigma_vix = std::stod(value);
            } else if (key == "sigma_option" && value != "N/A") {
                params.sigma_option = std::stod(value);
            } else if (key == "sigma_impl" && value != "N/A") {
                params.sigma_vix = std::stod(value);
            } else if (key == "option_iv_strike" && value != "N/A") {
                params.option_iv_strike = std::stod(value);
            } else if (key == "option_iv_rows") {
                params.option_iv_rows = std::stol(value);
            }
        } catch (const std::exception& e) {
            std::cerr << "[params_loader] Skipped bad line: " << line
                      << " (" << e.what() << ")\n";
        }
    }

    if (core_values < 6) {
        std::cerr << "[params_loader] '" << params_file
                  << "' is incomplete. Using synthetic defaults.\n\n";
        return MarketParams{};
    }

    try {
        validate_or_throw(params);
    } catch (const std::exception& e) {
        std::cerr << "[params_loader] Invalid params in '" << params_file
                  << "': " << e.what() << ". Using synthetic defaults.\n\n";
        return MarketParams{};
    }

    params.loaded_from_file = true;
    std::cout << "[params_loader] Loaded market params from '" << params_file << "'\n\n";
    return params;
}
