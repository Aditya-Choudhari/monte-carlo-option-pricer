"""
Fetch market inputs for the C++ Monte Carlo option pricer.

Data source: yfinance.

Examples:
    python scripts/fetch_params.py
    python scripts/fetch_params.py AAPL --expiry 0.5 --sims 500000
    python scripts/fetch_params.py MSFT --vol-source option-chain --run
"""

from __future__ import annotations

import argparse
import datetime as dt
import math
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

import numpy as np
import yfinance as yf


PROJECT_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUTPUT = PROJECT_ROOT / "data" / "market_params.txt"


@dataclass
class OptionIV:
    implied_vol: float
    expiry_date: str
    strike: float
    source_rows: int


def latest_close(symbol: str, period: str = "5d") -> float:
    ticker = yf.Ticker(symbol)
    history = ticker.history(period=period, auto_adjust=False)
    if history.empty:
        raise RuntimeError(f"No price history returned for {symbol}")
    return float(history["Close"].dropna().iloc[-1])


def risk_free_rate() -> float:
    try:
        return latest_close("^IRX") / 100.0
    except Exception as exc:
        print(f"[warn] Could not fetch ^IRX ({exc}); using fallback 3.68%.")
        return 0.0368


def historical_volatility(symbol: str, lookback_days: int = 30) -> float | None:
    history = yf.Ticker(symbol).history(period="90d", auto_adjust=False)
    closes = history["Close"].dropna()
    if len(closes) < max(10, lookback_days // 2):
        return None

    log_returns = np.log(closes / closes.shift(1)).dropna()
    recent = log_returns.iloc[-lookback_days:]
    return float(recent.std() * math.sqrt(252))


def vix_volatility() -> float | None:
    try:
        return latest_close("^VIX") / 100.0
    except Exception as exc:
        print(f"[warn] Could not fetch ^VIX ({exc}); VIX volatility unavailable.")
        return None


def years_from_expiry_date(expiry_date: str) -> float:
    expiry = dt.date.fromisoformat(expiry_date)
    today = dt.date.today()
    return max((expiry - today).days / 365.0, 1.0 / 365.0)


def closest_option_expiry(ticker: yf.Ticker, target_T: float) -> str | None:
    expiries = list(ticker.options)
    if not expiries:
        return None

    return min(expiries, key=lambda value: abs(years_from_expiry_date(value) - target_T))


def option_chain_implied_volatility(symbol: str, target_strike: float, target_T: float) -> OptionIV | None:
    ticker = yf.Ticker(symbol)
    expiry = closest_option_expiry(ticker, target_T)
    if expiry is None:
        return None

    chain = ticker.option_chain(expiry)
    frames = []
    for frame in (chain.calls, chain.puts):
        if frame is not None and not frame.empty:
            frames.append(frame[["strike", "impliedVolatility", "volume", "openInterest"]])

    if not frames:
        return None

    options = np.concatenate([frame.to_records(index=False) for frame in frames])
    cleaned = []
    for row in options:
        strike = float(row["strike"])
        iv = float(row["impliedVolatility"])
        if math.isfinite(strike) and math.isfinite(iv) and 0.01 <= iv <= 5.0:
            cleaned.append((strike, iv))

    if not cleaned:
        return None

    cleaned.sort(key=lambda item: abs(item[0] - target_strike))
    nearest = cleaned[: min(4, len(cleaned))]
    avg_iv = float(sum(iv for _, iv in nearest) / len(nearest))
    avg_strike = float(sum(strike for strike, _ in nearest) / len(nearest))

    return OptionIV(
        implied_vol=avg_iv,
        expiry_date=expiry,
        strike=avg_strike,
        source_rows=len(nearest),
    )


def choose_sigma(
    source: str,
    hist: float | None,
    vix: float | None,
    option_iv: OptionIV | None,
) -> tuple[float, str]:
    option_value = option_iv.implied_vol if option_iv is not None else None

    if source == "option-chain":
        if option_value is not None:
            return option_value, "option-chain"
        print("[warn] Option-chain IV unavailable; falling back to VIX/historical.")
        if vix is not None:
            return vix, "vix-fallback"
        if hist is not None:
            return hist, "historical-fallback"
        return 0.20, "default-fallback"

    if source == "historical":
        if hist is None:
            raise RuntimeError("Historical volatility is unavailable.")
        return hist, "historical"

    if source == "vix":
        if vix is not None:
            return vix, "vix"
        if hist is not None:
            print("[warn] Falling back to historical volatility.")
            return hist, "historical-fallback"
        return 0.20, "default-fallback"

    if source == "blend":
        values = [v for v in (hist, vix, option_value) if v is not None]
        if not values:
            return 0.20, "default-fallback"
        return float(sum(values) / len(values)), "blend"

    raise ValueError(f"Unknown volatility source: {source}")


def write_params(path: Path, values: dict[str, str]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)

    lines = [
        f"# Auto-generated by scripts/fetch_params.py on {values['date']}",
        "# Source: yfinance",
    ]
    lines.extend(f"{key}={value}" for key, value in values.items())
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def pricer_executable() -> Path | None:
    candidates = [
        PROJECT_ROOT / "build" / "Release" / "mc_pricer.exe",
        PROJECT_ROOT / "build" / "Debug" / "mc_pricer.exe",
        PROJECT_ROOT / "build" / "mc_pricer.exe",
        PROJECT_ROOT / "build" / "mc_pricer",
        PROJECT_ROOT / "mc_pricer.exe",
        PROJECT_ROOT / "mc_pricer",
    ]
    for candidate in candidates:
        if candidate.exists():
            return candidate
    return None


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Fetch live market parameters for the Monte Carlo option pricer."
    )
    parser.add_argument("ticker", nargs="?", default="SPY", help="Ticker symbol, default SPY")
    parser.add_argument("--expiry", "-t", type=float, default=1.0, help="Years to expiry")
    parser.add_argument("--sims", "-n", type=int, default=1_000_000, help="Monte Carlo paths")
    parser.add_argument(
        "--vol-source",
        choices=["option-chain", "vix", "historical", "blend"],
        default="option-chain",
        help="Volatility source for sigma",
    )
    parser.add_argument(
        "--strike",
        type=float,
        default=None,
        help="Override strike. Default is rounded ATM strike.",
    )
    parser.add_argument(
        "--expiry-date",
        type=str,
        default=None,
        help="Override expiry date as YYYY-MM-DD. Also updates T.",
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=DEFAULT_OUTPUT,
        help="Output params file",
    )
    parser.add_argument("--run", action="store_true", help="Run the compiled C++ pricer")
    return parser.parse_args()


def main() -> int:
    args = parse_args()

    if args.expiry <= 0:
        raise ValueError("--expiry must be positive")
    if args.sims < 2:
        raise ValueError("--sims must be at least 2")
    if args.strike is not None and args.strike <= 0:
        raise ValueError("--strike must be positive")

    ticker = args.ticker.upper()
    today = dt.date.today().isoformat()
    expiry_T = years_from_expiry_date(args.expiry_date) if args.expiry_date else args.expiry

    print(f"\nFetching market data for {ticker}")
    print("=" * 48)

    spot = latest_close(ticker)
    strike = float(args.strike) if args.strike is not None else float(round(spot))
    rate = risk_free_rate()
    hist_vol = historical_volatility(ticker)
    vix_vol = vix_volatility()
    option_iv = option_chain_implied_volatility(ticker, strike, expiry_T)
    sigma, sigma_source = choose_sigma(args.vol_source, hist_vol, vix_vol, option_iv)

    print(f"Spot price          : ${spot:.2f}")
    print(f"Strike              : ${strike:.2f}")
    print(f"Risk-free rate      : {rate * 100:.4f}%")
    print(f"Historical vol      : {hist_vol * 100:.2f}%" if hist_vol else "Historical vol      : N/A")
    print(f"VIX implied vol     : {vix_vol * 100:.2f}%" if vix_vol else "VIX implied vol     : N/A")
    if option_iv:
        print(
            "Option-chain IV     : "
            f"{option_iv.implied_vol * 100:.2f}% "
            f"(expiry {option_iv.expiry_date}, near strike ${option_iv.strike:.2f})"
        )
    else:
        print("Option-chain IV     : N/A")
    print(f"Selected sigma      : {sigma * 100:.2f}% ({sigma_source})")
    print(f"Expiry              : {expiry_T:.6f} year(s)")
    print(f"Simulations         : {args.sims:,}")

    values = {
        "ticker": ticker,
        "date": today,
        "data_source": "yfinance",
        "sigma_source": sigma_source,
        "option_expiry": option_iv.expiry_date if option_iv else "N/A",
        "option_iv_strike": f"{option_iv.strike:.6f}" if option_iv else "N/A",
        "option_iv_rows": str(option_iv.source_rows) if option_iv else "0",
        "S": f"{spot:.6f}",
        "K": f"{strike:.6f}",
        "r": f"{rate:.6f}",
        "sigma": f"{sigma:.6f}",
        "sigma_hist": f"{hist_vol:.6f}" if hist_vol is not None else "N/A",
        "sigma_vix": f"{vix_vol:.6f}" if vix_vol is not None else "N/A",
        "sigma_option": f"{option_iv.implied_vol:.6f}" if option_iv else "N/A",
        "T": f"{expiry_T:.6f}",
        "N": str(args.sims),
    }

    output = args.output
    if not output.is_absolute():
        output = PROJECT_ROOT / output
    write_params(output, values)
    print(f"\nWrote params to {output}")

    if args.run:
        exe = pricer_executable()
        if exe is None:
            print("\n[info] C++ executable not found. Build with:")
            print("       cmake -S . -B build -DCMAKE_BUILD_TYPE=Release")
            print("       cmake --build build --config Release")
            return 0

        print(f"\nRunning {exe.name}...\n")
        completed = subprocess.run([str(exe), str(output)], cwd=PROJECT_ROOT)
        return completed.returncode

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
