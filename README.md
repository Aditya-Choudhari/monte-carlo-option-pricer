# Live Monte Carlo Option Pricer

An intermediate-level C++ project that prices European call and put options with:

- Black-Scholes closed-form pricing and Greeks
- Monte Carlo pricing under geometric Brownian motion
- Live market parameter fetching through Python and `yfinance`
- CSV outputs for base case, volatility sensitivity, strike sweep, convergence, and payoff distribution
- Runtime-conscious simulation using STL `<random>`, preallocated batches, and online statistics

## Project Layout

.
|-- CMakeLists.txt
|-- README.md
|-- requirements.txt
|-- data/
|   `-- market_params.txt
|-- include/
|   |-- black_scholes.h
|   |-- csv_writer.h
|   |-- monte_carlo.h
|   `-- params_loader.h
|-- scripts/
|   `-- fetch_params.py
`-- src/
    |-- black_scholes.cpp
    |-- csv_writer.cpp
    |-- main.cpp
    |-- monte_carlo.cpp
    `-- params_loader.cpp


## Build

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Run With Existing Sample Data

From the project root:

```powershell
.\build\Release\mc_pricer.exe
```

On single-config generators, the binary may be:

```bash
./build/mc_pricer
```

## Fetch Fresh Market Data

Install Python dependencies:

```powershell
python -m pip install -r requirements.txt
```

Fetch parameters for SPY:

```powershell
python scripts/fetch_params.py SPY --expiry 1 --sims 1000000
```

By default the script tries to use the ticker's own option chain for near-the-money implied volatility. You can override that if need be:

```powershell
python scripts/fetch_params.py AAPL --vol-source option-chain
python scripts/fetch_params.py AAPL --vol-source historical
python scripts/fetch_params.py AAPL --vol-source vix
python scripts/fetch_params.py AAPL --vol-source blend
```

You can also choose a custom strike or option expiry date:

```powershell
python scripts/fetch_params.py MSFT --strike 450 --expiry-date 2026-09-18
```

Fetch parameters and immediately run the compiled pricer:

```powershell
python scripts/fetch_params.py AAPL --expiry 0.5 --sims 500000 --run
```

The Python script writes `data/market_params.txt`. The C++ program reads that file by default.

## Outputs

The executable writes these files into `results/`:

- `market_inputs.csv`: exact inputs and data provenance used by the run
- `base_case.csv`: input parameters, Monte Carlo price, Black-Scholes price, Greeks
- `volatility_sensitivity.csv`: ATM call price across nearby volatility levels
- `strike_sweep.csv`: call prices across strikes from 70% to 130% of spot
- `convergence.csv`: Monte Carlo accuracy as the number of paths increases
- `payoffs_call.csv`: discounted payoff samples for histogram analysis

## Model Notes

Monte Carlo uses the exact terminal stock formula for geometric Brownian motion:

```text
S_T = S * exp((r - 0.5 * sigma^2) * T + sigma * sqrt(T) * Z)
```

where `Z` is a standard normal random variable.

The Black-Scholes formula is used as the benchmark because European options have a closed-form solution under the model assumptions.

## Implementation Details

- `std::mt19937_64` and `std::normal_distribution<double>` generate standard normal shocks.
- `monte_carlo_price()` uses a batched simulation loop with a reusable preallocated buffer.
- Mean and variance are accumulated online, so the pricer does not need to keep every payoff in memory.
- `simulate_payoffs()` still returns a payoff vector for the smaller CSV distribution export.
- CSV output is written with standard C++ file streams.
- The Python fetcher records whether sigma came from the ticker option chain, VIX, historical volatility, a blend, or a fallback.

## Example Data File

```text
ticker=SPY
date=2026-05-17
data_source=yfinance
sigma_source=option-chain
option_expiry=2027-06-17
option_iv_strike=737.500000
option_iv_rows=4
S=739.169983
K=739.000000
r=0.035880
sigma=0.198162
sigma_hist=0.118372
sigma_vix=0.184300
sigma_option=0.198162
T=1.000000
N=1000000
```
