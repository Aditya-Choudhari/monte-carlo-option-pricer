#include "monte_carlo.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <stdexcept>

namespace {

void validate_inputs(double S, double K, double sigma, double T, long num_sims,
                     const std::string& type, bool require_variance)
{
    if (S <= 0.0) throw std::invalid_argument("S must be positive");
    if (K <= 0.0) throw std::invalid_argument("K must be positive");
    if (sigma <= 0.0) throw std::invalid_argument("sigma must be positive");
    if (T <= 0.0) throw std::invalid_argument("T must be positive");
    if (num_sims <= 0) throw std::invalid_argument("num_sims must be positive");
    if (require_variance && num_sims < 2) {
        throw std::invalid_argument("num_sims must be at least 2 for standard error");
    }
    if (type != "call" && type != "put") {
        throw std::invalid_argument("type must be 'call' or 'put'");
    }
}

std::vector<double> run_simulation(double S, double K, double r, double sigma,
                                   double T, long num_sims,
                                   bool is_call, unsigned seed)
{
    std::mt19937_64 rng(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    const double drift = (r - 0.5 * sigma * sigma) * T;
    const double diffusion = sigma * std::sqrt(T);

    std::vector<double> payoffs(static_cast<std::size_t>(num_sims));

    for (long i = 0; i < num_sims; ++i) {
        const double z = normal(rng);
        const double terminal_price = S * std::exp(drift + diffusion * z);
        payoffs[static_cast<std::size_t>(i)] =
            is_call ? std::max(terminal_price - K, 0.0)
                    : std::max(K - terminal_price, 0.0);
    }

    return payoffs;
}

double payoff_from_normal(double S, double K, double drift, double diffusion,
                          double z, bool is_call)
{
    const double terminal_price = S * std::exp(drift + diffusion * z);
    return is_call ? std::max(terminal_price - K, 0.0)
                   : std::max(K - terminal_price, 0.0);
}

} // namespace

MCResult monte_carlo_price(double S, double K, double r, double sigma, double T,
                           long num_sims, const std::string& type,
                           unsigned seed)
{
    return monte_carlo_price_batched(S, K, r, sigma, T, num_sims, type, 8192, seed);
}

MCResult monte_carlo_price_batched(double S, double K, double r, double sigma, double T,
                                   long num_sims, const std::string& type,
                                   std::size_t batch_size,
                                   unsigned seed)
{
    validate_inputs(S, K, sigma, T, num_sims, type, true);
    if (batch_size == 0) {
        throw std::invalid_argument("batch_size must be positive");
    }

    const bool is_call = (type == "call");
    const double discount = std::exp(-r * T);
    const double drift = (r - 0.5 * sigma * sigma) * T;
    const double diffusion = sigma * std::sqrt(T);

    std::mt19937_64 rng(seed);
    std::normal_distribution<double> normal(0.0, 1.0);

    // Reuse one preallocated batch buffer instead of storing every simulated path.
    std::vector<double> batch(batch_size);

    long generated = 0;
    long count = 0;
    double mean = 0.0;
    double m2 = 0.0;

    while (generated < num_sims) {
        const std::size_t current_batch = static_cast<std::size_t>(
            std::min<long>(static_cast<long>(batch.size()), num_sims - generated)
        );

        for (std::size_t i = 0; i < current_batch; ++i) {
            batch[i] = payoff_from_normal(S, K, drift, diffusion, normal(rng), is_call);
        }

        for (std::size_t i = 0; i < current_batch; ++i) {
            ++count;
            const double delta = batch[i] - mean;
            mean += delta / static_cast<double>(count);
            const double delta2 = batch[i] - mean;
            m2 += delta * delta2;
        }

        generated += static_cast<long>(current_batch);
    }

    const double sample_variance = m2 / static_cast<double>(count - 1);
    const double standard_error =
        discount * std::sqrt(sample_variance / static_cast<double>(count));
    const double price = discount * mean;

    return MCResult{
        price,
        standard_error,
        price - 1.96 * standard_error,
        price + 1.96 * standard_error,
        num_sims
    };
}

std::vector<double> simulate_payoffs(double S, double K, double r, double sigma,
                                     double T, long num_sims,
                                     const std::string& type, unsigned seed)
{
    validate_inputs(S, K, sigma, T, num_sims, type, false);

    const bool is_call = (type == "call");
    auto payoffs = run_simulation(S, K, r, sigma, T, num_sims, is_call, seed);

    const double discount = std::exp(-r * T);
    for (double& payoff : payoffs) {
        payoff *= discount;
    }

    return payoffs;
}
