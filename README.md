# Automated Data Reconciliation Tool

A lightweight C++ tool that automates a common audit task. It compares an internal sales report against a bank statement and writes every discrepancy to a CSV report, replacing manual line-by-line checking.

## What it checks

| Type | Meaning |
| --- | --- |
| `AMOUNT_MISMATCH` | The ID is in both files, but the amounts differ |
| `MISSING_IN_BANK` | Recorded in sales but never reached the bank |
| `MISSING_IN_SALES` | In the bank statement but missing from internal records |
| `DUPLICATE_ID` | The same transaction ID appears twice in one file |
| `INVALID_AMOUNT` | The amount can't be read as a number |
| `MALFORMED_ROW` | The row is missing columns or has an empty ID |

Amounts like `1,199.99` and `$15.25` are read correctly, and differences under half a cent are treated as a match.

## How it works

Each file is loaded into a `std::map` keyed by transaction ID, so every lookup is fast even on large files. The `TransactionFile` class handles CSV parsing and input validation, and the `Reconciler` class compares the two maps in both directions and writes the report.

## Requirements

- A C++17 compiler (g++ or clang++)

## Build

```bash
git clone https://github.com/t-a-s-o/Automated-Data-Reconciliation-Tool.git
cd Automated-Data-Reconciliation-Tool
g++ -std=c++17 -O2 -o data_reconciliation data_reconciliation.cpp
```

## Usage

Try it on the included example data:

```bash
./data_reconciliation examples/sales_report.csv examples/bank_statement.csv
```

```text
--- Reconciliation Summary ---
Sales records: 6 | Bank records: 6
Matched: 4
AMOUNT_MISMATCH: 1
DUPLICATE_ID: 1
INVALID_AMOUNT: 1
MISSING_IN_BANK: 1
MISSING_IN_SALES: 1
Total discrepancies: 5
Report written to discrepancy_report.csv
```

To use your own data, put `sales_report.csv` and `bank_statement.csv` in a `sample_data/` folder and run `./data_reconciliation` with no arguments. These files are listed in `.gitignore`, so real financial data never gets committed. You can also pass any paths directly:

```bash
./data_reconciliation path/to/sales.csv path/to/bank.csv path/to/report.csv
```

## Input format

Each file needs a header row with a `transaction_id` (or `id`) column and an `amount` column. Any other columns, such as dates or customer names, are ignored.

## License

Distributed under the MIT License. See `LICENSE` for more information.
