# bank-system-oop

A small object-oriented banking simulation in C++17. It models accounts and
a bank that owns them, with money held as integer cents so balances never
suffer floating-point rounding.

## Layout

| File | Purpose |
| --- | --- |
| `src/money.hpp/.cpp` | `Cents` type plus `parseMoney("12.34")` / `formatMoney(1234)` |
| `src/account.hpp/.cpp` | `Account` base class plus `CheckingAccount` (overdraft) and `SavingsAccount` (monthly interest) |
| `src/bank.hpp/.cpp` | `Bank`: opens accounts with sequential ids, looks them up, totals |
| `src/main.cpp` | `bank`, an interactive command loop over a `Bank` |
| `tests/tests.cpp` | Self-contained unit tests (no framework needed) |

## Build and run

```sh
make            # builds build/bank and runs the tests
make test       # tests only
./build/bank    # then type `help`
```

Without make:

```sh
g++ -std=c++17 -Wall -Wextra -Isrc src/*.cpp -o bank
```

## Example session

```
> open Ada Lovelace
opened account 1
> deposit 1 100
balance 100.00
> withdraw 1 30.25
balance 69.75
> withdraw 1 500
error: insufficient funds in account 1
> list
1	basic	Ada Lovelace	69.75
total	69.75
```

## Account types

| Kind | Opened with | Behaviour |
| --- | --- | --- |
| basic | `open NAME` | balance may not go below zero |
| checking | `open-checking LIMIT NAME` | may be overdrawn down to `-LIMIT` |
| savings | `open-savings RATE NAME` | no overdraft; `interest` credits `RATE / 12` percent per month, rounded half up to the cent |

Account types share the `Account` interface; each subclass only overrides
`kind()` and, for overdrafts, the protected `minimumBalance()` hook, so
`withdraw()` validation lives in one place.

Invalid amounts (negative, zero, more than two decimals) are rejected with an
error message and leave balances untouched.
