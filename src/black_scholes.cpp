#include "black_scholes.h"

#include <cmath>
#include <stdexcept>

namespace {

constexpr double SQRT_2 = 1.41421356237309504880;
constexpr double SQRT_2PI = 2.50662827463100050242;

double norm_cdf(double x) {
    return 0.5 * std::erfc(-x / SQRT_2);
}

double norm_pdf(double x) {
    return std::exp(-0.5 * x * x) / SQRT_2PI;
}

} // namespace

BSResult black_scholes(double S, double K, double r, double sigma, double T,
                       const std::string& type)
{
    if (S <= 0.0) throw std::invalid_argument("S must be positive");
    if (K <= 0.0) throw std::invalid_argument("K must be positive");
    if (sigma <= 0.0) throw std::invalid_argument("sigma must be positive");
    if (T <= 0.0) throw std::invalid_argument("T must be positive");

    const bool is_call = (type == "call");
    if (!is_call && type != "put") {
        throw std::invalid_argument("type must be 'call' or 'put'");
    }

    const double sqrt_T = std::sqrt(T);
    const double d1 = (std::log(S / K) + (r + 0.5 * sigma * sigma) * T)
                    / (sigma * sqrt_T);
    const double d2 = d1 - sigma * sqrt_T;
    const double discount = std::exp(-r * T);

    const double Nd1 = norm_cdf(d1);
    const double Nd2 = norm_cdf(d2);
    const double Nnd1 = norm_cdf(-d1);
    const double Nnd2 = norm_cdf(-d2);
    const double pdf_d1 = norm_pdf(d1);

    BSResult result{};

    if (is_call) {
        result.price = S * Nd1 - K * discount * Nd2;
        result.delta = Nd1;
        result.theta = (-S * pdf_d1 * sigma / (2.0 * sqrt_T)
                       - r * K * discount * Nd2) / 365.0;
        result.rho = K * T * discount * Nd2;
    } else {
        result.price = K * discount * Nnd2 - S * Nnd1;
        result.delta = Nd1 - 1.0;
        result.theta = (-S * pdf_d1 * sigma / (2.0 * sqrt_T)
                       + r * K * discount * Nnd2) / 365.0;
        result.rho = -K * T * discount * Nnd2;
    }

    result.gamma = pdf_d1 / (S * sigma * sqrt_T);
    result.vega = S * pdf_d1 * sqrt_T;

    return result;
}
