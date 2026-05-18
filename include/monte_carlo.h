#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct MCResult {
    double price;
    double std_error;
    double ci_lower;
    double ci_upper;
    long num_sims;
};

MCResult monte_carlo_price(double S, double K, double r, double sigma, double T,
                           long num_sims, const std::string& type,
                           unsigned seed = 42);

MCResult monte_carlo_price_batched(double S, double K, double r, double sigma, double T,
                                   long num_sims, const std::string& type,
                                   std::size_t batch_size = 8192,
                                   unsigned seed = 42);

std::vector<double> simulate_payoffs(double S, double K, double r, double sigma,
                                     double T, long num_sims,
                                     const std::string& type,
                                     unsigned seed = 123);
