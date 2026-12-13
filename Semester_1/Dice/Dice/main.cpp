#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "dice.h"

namespace {

    namespace fs = std::filesystem;

    struct Distribution {
        std::map<int, long long> counts;
        long long trials = 0;

        void Add(int value) {
            ++counts[value];
            ++trials;
        }
    };
 
    bool SaveDistribution(const Distribution& distribution, int min_sum,
        int max_sum, const fs::path& path) {
        std::ofstream out(path);
        if (!out) return false;

        const long double trials = distribution.trials > 0
            ? static_cast<long double>(distribution.trials)
            : 1.0L;

        out << "Sum;Count;Frequency\n";
        out << std::fixed << std::setprecision(9);

        for (int value = min_sum; value <= max_sum; ++value) {
            const auto observed = distribution.counts.find(value);
            const long long count =
                observed == distribution.counts.end() ? 0 : observed->second;

            out << value << ';' << count << ';'
                << static_cast<double>(count / trials) << '\n';
        }
        return static_cast<bool>(out);
    }

}  

/* 
int main() {
    const std::vector<std::string> specs = { "1d6",  "2d6",  "3d6",
                                            "1d10", "2d10", "3d10" };
    constexpr int kTrials = 100'000;

    std::error_code error;
    const fs::path output_dir = "data";
    fs::create_directories(output_dir, error);
    if (error) {
        std::cout << "Cannot create data directory: " << error.message() << '\n';
        return 1;
    }

    std::cout << "Output directory: " << fs::absolute(output_dir).string() << "\n\n";
    std::cout << std::left << std::setw(8) << "Spec" << std::setw(10) << "Trials"
        << std::setw(8) << "Min" << std::setw(8) << "Max" << "File\n";

    bool all_ok = true;

    for (const std::string& spec : specs) {
        std::vector<dice::Dice> pool;
        std::string parse_error;
        if (!dice::Parse(spec, &pool, &parse_error)) {
            std::cout << "Skip " << spec << ": " << parse_error << '\n';
            continue;
        }

        int min_sum = 0;
        int max_sum = 0;
        for (const dice::Dice& die : pool) {
            min_sum += die.count + die.modifier;
            max_sum += die.count * die.sides + die.modifier;
        }

        Distribution distribution;
        for (int i = 0; i < kTrials; ++i) {
            distribution.Add(dice::RollDice(pool));
        }

        const fs::path path = output_dir / ("dist_" + spec + ".csv");
        const bool saved =
            SaveDistribution(distribution, min_sum, max_sum, path);
        all_ok = all_ok && saved;

        std::cout << std::setw(8) << spec << std::setw(10) << distribution.trials
            << std::setw(8) << min_sum << std::setw(8) << max_sum
            << (saved ? path.filename().string() : "WRITE FAILED") << '\n';
    }

    std::cout << '\n';
    if (!all_ok) {
        std::cout << "Some data files were not written.\n";
        return 1;
    }

    std::cout << "Done. Distribution CSV files: "
        << fs::absolute(output_dir).string() << '\n';
    return 0;
}
*/
int main() {
    const std::vector<std::string> specs = {
        "1d6", "1d10", "2d6+2,3d10", "2d7+8","3d12-4,d10, 2d4+3"
    };
    constexpr int kRolls = 5;

    std::cout << "Sample rolls:\n";

    for (const std::string& spec : specs) {
        std::vector<dice::Dice> pool;
        std::string error;
        if (!dice::Parse(spec, &pool, &error)) {
            std::cout << spec << ": " << error << '\n';
            continue;
        }

        std::cout << "  " << std::left << std::setw(14) << spec << ':';
        for (int i = 0; i < kRolls; ++i) {
            std::cout << ' ' << dice::RollDice(pool);
        }
        std::cout << '\n';
    }

    return 0;
}
