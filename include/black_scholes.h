#pragma once

#include <string>

struct BSResult {
    double price;
    double delta;
    double gamma;
    double vega;
    double theta;
    double rho;
};

BSResult black_scholes(double S, double K, double r, double sigma, double T,
                       const std::string& type);
