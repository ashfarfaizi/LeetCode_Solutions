# bank-system-oop

A small object-oriented banking simulation in C++17. It models accounts and
a bank that owns them, with money held as integer cents so balances never
suffer floating-point rounding.

## Layout

| File | Purpose |
| --- | --- |
| `src/money.hpp/.cpp` | `Cents` type plus `parseMoney("12.34")` / `formatMoney(1234)` |
| `src/account.hpp/.cpp` | `Account` base class plus `CheckingAccount` (overdraft) and `SavingsAccount` (monthly interest) |
| `src/bank.hpp/.cpp` | `Bank`: opens accounts with sequential ids, looks them up, transfers, totals |
| `src/csv.hpp/.cpp` | CSV quoting and statement export |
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

`find TEXT` works like `list` but only shows accounts whose owner name
contains `TEXT` (case-insensitive), with a subtotal for just those accounts:

```
> find love
1	basic	Ada Lovelace	69.75
total	69.75
```

`top [N]` ranks the `N` accounts with the largest balances (3 by default);
equal balances are listed in id order:

```
> top 2
1.	3	Cy	900.00
2.	1	Ada Lovelace	69.75
```

`overdrawn` lists accounts below zero, deepest debt first, with how much
overdraft each has left, followed by the total owed:

```
> overdrawn
2	Cy	-250.00	250.00 left
1	Ada	-10.00	490.00 left
total	-260.00
```

`summary` totals the bank per account type, showing how much of each total
is overdraft debt:

```
> summary
basic	1	25.00
checking	2	-30.00	(overdrawn 40.00)
savings	1	0.00
all	4	-5.00
```

## Account types

| Kind | Opened with | Behaviour |
| --- | --- | --- |
| basic | `open NAME` | balance may not go below zero |
| checking | `open-checking LIMIT NAME` | may be overdrawn down to `-LIMIT` |
| savings | `open-savings RATE NAME` | no overdraft; `interest` credits `RATE / 12` percent per month, rounded half up to the cent |

A checking account's limit can be changed later with `set-limit ID LIMIT`.
Lowering it is refused while the account is overdrawn by more than the new
limit, so an existing debt never silently breaks the rules:

```
> set-limit 2 50
error: account 2 is overdrawn by 80.00, more than the new limit
```

A savings account's rate can be changed with `set-rate ID RATE` (an annual
percentage, as for `open-savings`). The new rate applies from the next
`interest` payment; interest already paid stays on the statement:

```
> set-rate 3 2.25
interest rate of account 3 is now 2.25%
```

`available ID` shows how much could be withdrawn right now: the balance plus
whatever overdraft a checking account has left (never below zero):

```
> open-checking 100 Bo
opened account 2
> withdraw 2 30
balance -30.00
> available 2
available 70.00
```

Account types share the `Account` interface; each subclass only overrides
`kind()` and, for overdrafts, the protected `minimumBalance()` hook, so
`withdraw()` validation lives in one place.

## Transfers and statements

`transfer FROM TO AMOUNT` checks that both accounts exist and that the source
can cover the amount (including any overdraft) *before* changing anything, so
a failed transfer never leaves money half-moved. Every successful deposit,
withdrawal, transfer leg and interest payment is recorded on the account:

```
> statement 1
deposit                   +50.00       50.00
transfer to 2             -20.00       30.00
```

`statement ID N` shows only the last `N` entries, which keeps long-lived
accounts readable:

```
> statement 1 1
transfer to 2             -20.00       30.00
```

`deposit` and `withdraw` take an optional memo after the amount, which is
shown on the statement instead of the default label:

```
> deposit 1 50
balance 50.00
> deposit 1 12.5 gift from Bo
balance 62.50
> withdraw 1 2 coffee
balance 60.50
> statement 1
deposit                   +50.00       50.00
gift from Bo              +12.50       62.50
coffee                     -2.00       60.50
```

`search ID TEXT` shows only the statement entries whose memo contains
`TEXT` (ignoring case), followed by how many matched and their net effect on
the balance — handy for answering "how much went on coffee this month?":

```
> search 1 coffee
Coffee at Joe's            -2.50       47.50
coffee beans               -3.00       32.50
2 entries, net -5.50
```

In code, `Account::totalIn()` and `Account::totalOut()` give the money that
has flowed into and out of an account over its whole history (both
positive), so `balance() == totalIn() - totalOut()` always holds.
`Account::lowestBalance()` and `Account::highestBalance()` report the lowest
and highest running balance the account has ever had (starting from the
opening zero), e.g. how far a checking account has gone into its overdraft.
`Account::largestCredit()` and `Account::largestDebit()` return the biggest
single movement in each direction (earliest on a tie), or `std::nullopt` if
there has been none.

`Bank::consolidate(from, into)` folds one account into another and closes
it: a positive balance moves into `into`, an overdraft is paid off from it,
and the signed amount `into` gained is returned. Like `transfer`, it is
all-or-nothing, so a target that cannot cover the debt leaves both accounts
as they were.

`Bank::closeEmpty()` sweeps away every account sitting at exactly zero and
returns the closed ids; `closeEmpty(true)` is gentler and only removes
accounts that were opened but never used (empty history).

## CSV export

`csv ID` prints the full statement as CSV, ready to redirect into a
spreadsheet. Memos containing commas, quotes or newlines are quoted the way
RFC 4180 expects:

```
> csv 1
memo,amount,balance
deposit,50.00,50.00
"gift, from Bo",12.50,62.50
```

## Renaming

`rename ID NAME` changes an account holder's name (for example after a
marriage). The id, balance and statement are kept as they are:

```
> rename 1 Ada King
renamed account 1 to Ada King
```

## Closing accounts

`close ID` removes an account, but only when its balance is exactly `0.00`;
move the money out (or pay off an overdraft) first. Closed ids are never
reused, so old statements and receipts stay unambiguous.

Invalid amounts (negative, zero, more than two decimals) are rejected with an
error message and leave balances untouched.
