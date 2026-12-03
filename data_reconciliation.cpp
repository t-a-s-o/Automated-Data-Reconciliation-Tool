// Automated Data Reconciliation Tool
// Compares an internal sales report against a bank statement and writes every
// discrepancy to a CSV report.
//
// Build:  g++ -std=c++17 -O2 -o data_reconciliation data_reconciliation.cpp
// Usage:  ./data_reconciliation [sales.csv] [bank.csv] [report.csv]
//
// Each input is a CSV with a header row containing an ID column
// ("transaction_id" or "id") and an "amount" column. Other columns are ignored.

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string trim(const std::string& s) {
    const auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Splits one CSV line, honoring double-quoted fields ("1,250.00").
std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += c;
        }
    }
    fields.push_back(trim(field));
    return fields;
}

// Parses "1,250.00", "$99.90" or "-15" into a number.
std::optional<double> parseAmount(std::string text) {
    std::string cleaned;
    for (char c : text) {
        if (c != ',' && c != '$') cleaned += c;
    }
    if (cleaned.empty()) return std::nullopt;
    try {
        size_t used = 0;
        const double value = std::stod(cleaned, &used);
        if (used != cleaned.size()) return std::nullopt;
        return value;
    } catch (...) {
        return std::nullopt;
    }
}

std::string csvEscape(const std::string& s) {
    if (s.find_first_of(",\"\n") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) out += (c == '"') ? std::string("\"\"") : std::string(1, c);
    return out + "\"";
}

std::string money(double v) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2) << v;
    return os.str();
}

}  // namespace

// One discrepancy found while reconciling.
struct Discrepancy {
    std::string type;
    std::string id;
    std::string salesAmount;
    std::string bankAmount;
    std::string note;
};

// Loads a CSV of transactions keyed by ID and records anything it can't use.
class TransactionFile {
public:
    explicit TransactionFile(std::string label) : label_(std::move(label)) {}

    bool load(const std::string& path, std::vector<Discrepancy>& problems) {
        std::ifstream in(path);
        if (!in) {
            std::cerr << "Error: could not open " << label_ << " file: " << path << "\n";
            return false;
        }
        std::string line;
        if (!std::getline(in, line)) {
            std::cerr << "Error: " << path << " is empty\n";
            return false;
        }
        const auto header = splitCsv(line);
        int idCol = -1, amountCol = -1;
        for (size_t i = 0; i < header.size(); ++i) {
            const std::string name = toLower(header[i]);
            if (name == "transaction_id" || name == "id") idCol = static_cast<int>(i);
            if (name == "amount") amountCol = static_cast<int>(i);
        }
        if (idCol < 0 || amountCol < 0) {
            std::cerr << "Error: " << path
                      << " needs a header with \"transaction_id\" (or \"id\") and \"amount\"\n";
            return false;
        }

        int lineNo = 1;
        while (std::getline(in, line)) {
            ++lineNo;
            if (trim(line).empty()) continue;
            const auto fields = splitCsv(line);
            const std::string where = label_ + " line " + std::to_string(lineNo);
            if (static_cast<int>(fields.size()) <= std::max(idCol, amountCol)) {
                problems.push_back({"MALFORMED_ROW", "", "", "", where + ": missing columns"});
                continue;
            }
            const std::string id = fields[idCol];
            const auto amount = parseAmount(fields[amountCol]);
            if (id.empty()) {
                problems.push_back({"MALFORMED_ROW", "", "", "", where + ": empty ID"});
                continue;
            }
            if (!amount) {
                problems.push_back({"INVALID_AMOUNT", id, "", "",
                                    where + ": \"" + fields[amountCol] + "\" is not a number"});
                continue;
            }
            if (records_.count(id)) {
                problems.push_back({"DUPLICATE_ID", id, "", "",
                                    where + ": ID already appeared in the " + label_ + " file"});
                continue;
            }
            records_[id] = *amount;
        }
        return true;
    }

    const std::map<std::string, double>& records() const { return records_; }

private:
    std::string label_;
    std::map<std::string, double> records_;
};

// Compares the two files and collects every mismatch.
class Reconciler {
public:
    explicit Reconciler(double tolerance = 0.005) : tolerance_(tolerance) {}

    bool run(const std::string& salesPath, const std::string& bankPath) {
        TransactionFile sales("sales"), bank("bank");
        if (!sales.load(salesPath, discrepancies_) || !bank.load(bankPath, discrepancies_)) {
            return false;
        }
        salesCount_ = sales.records().size();
        bankCount_ = bank.records().size();

        for (const auto& [id, amount] : sales.records()) {
            const auto it = bank.records().find(id);
            if (it == bank.records().end()) {
                discrepancies_.push_back({"MISSING_IN_BANK", id, money(amount), "", ""});
            } else if (std::fabs(it->second - amount) > tolerance_) {
                discrepancies_.push_back({"AMOUNT_MISMATCH", id, money(amount), money(it->second),
                                          "difference " + money(it->second - amount)});
            } else {
                ++matched_;
            }
        }
        for (const auto& [id, amount] : bank.records()) {
            if (!sales.records().count(id)) {
                discrepancies_.push_back({"MISSING_IN_SALES", id, "", money(amount), ""});
            }
        }
        return true;
    }

    bool writeReport(const std::string& path) const {
        std::ofstream out(path);
        if (!out) {
            std::cerr << "Error: could not write " << path << "\n";
            return false;
        }
        out << "type,transaction_id,sales_amount,bank_amount,note\n";
        for (const auto& d : discrepancies_) {
            out << d.type << "," << csvEscape(d.id) << "," << d.salesAmount << "," << d.bankAmount
                << "," << csvEscape(d.note) << "\n";
        }
        return true;
    }

    void printSummary() const {
        std::map<std::string, int> counts;
        for (const auto& d : discrepancies_) ++counts[d.type];
        std::cout << "--- Reconciliation Summary ---\n";
        std::cout << "Sales records: " << salesCount_ << " | Bank records: " << bankCount_ << "\n";
        std::cout << "Matched: " << matched_ << "\n";
        for (const auto& [type, count] : counts) std::cout << type << ": " << count << "\n";
        std::cout << "Total discrepancies: " << discrepancies_.size() << "\n";
    }

private:
    double tolerance_;
    size_t salesCount_ = 0, bankCount_ = 0, matched_ = 0;
    std::vector<Discrepancy> discrepancies_;
};

int main(int argc, char* argv[]) {
    const std::string salesPath = argc > 1 ? argv[1] : "sample_data/sales_report.csv";
    const std::string bankPath = argc > 2 ? argv[2] : "sample_data/bank_statement.csv";
    const std::string reportPath = argc > 3 ? argv[3] : "discrepancy_report.csv";

    Reconciler auditor;
    if (!auditor.run(salesPath, bankPath)) return 1;
    auditor.printSummary();
    if (!auditor.writeReport(reportPath)) return 1;
    std::cout << "Report written to " << reportPath << "\n";
    return 0;
}
