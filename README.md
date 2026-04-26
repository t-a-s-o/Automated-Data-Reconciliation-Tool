A lightweight, C++ based automation utility designed to streamline the financial audit process. This tool automatically compares two datasets (e.g., internal sales reports vs. bank statements) and generates a report highlighting discrepancies, reducing manual data entry and human error.

Business Impact
In corporate environments, cross-referencing high-volume transaction data is time-consuming. This tool automates the validation process, allowing for faster closing of accounts and improved data integrity.

Features
Automated Comparison: Quickly identifies transaction ID matches, amount discrepancies, and missing records.

Audit-Ready Reporting: Generates a clean discrepancy_report.csv for easy review by management or accounting teams.

Efficient Parsing: Built in C++ for fast processing of large CSV datasets.

Getting Started
Prerequisites
C++ Compiler (e.g., g++)

Usage
Place your sales.report.csv and bank_statement.csv inside the sample_data/ folder.

Compile the tool:

Bash
g++ -o data_reconciliation data_reconciliation.cpp
Run the tool:

Bash
./data_reconciliation
View the results in the newly generated discrepancy_report.csv.

Logic Overview
The tool utilizes a map-based comparison algorithm to ensure that every record in the internal report is validated against the bank’s official statement. It categorizes mismatches into three distinct types:

Amount Mismatches: Records where IDs match but values differ.

Missing in Bank: Records present internally but absent in bank files.

Missing in Sales: Records found in bank files but missing from internal reports.

License
Distributed under the MIT License. See LICENSE for more information.