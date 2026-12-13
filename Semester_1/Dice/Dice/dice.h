#ifndef DICE_DICE_H_
#define DICE_DICE_H_

#include <cctype>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace dice {
    struct Dice {
        int count = 1;      
        int sides = 6;      
        int modifier = 0;  
    };

    namespace internal {

        inline std::mt19937& Engine() {
            static std::mt19937 engine(std::random_device{}());
            return engine;
        }

        // Парсер чисел
        inline bool ParseNumber(const std::string& text, int* value) {
            if (text.empty() || text.size() > 7) return false;
            int result = 0;
            for (const char c : text) {
                if (std::isdigit(static_cast<unsigned char>(c)) == 0) return false;
                result = result * 10 + (c - '0');
            }
            *value = result;
            return true;
        }

        // "2d6+2" -> Dice
        inline bool ParseGroup(const std::string& token, Dice* die, std::string* error) {
            size_t sign = std::string::npos;
            for (size_t i = 1; i < token.size(); ++i) {
                if (token[i] == '+' || token[i] == '-') {
                    sign = i;
                    break;
                }
            }

            const std::string body = token.substr(0, sign);
            if (sign != std::string::npos) {
                int magnitude = 0;
                if (!ParseNumber(token.substr(sign + 1), &magnitude)) {
                    if (error != nullptr) *error = "bad modifier: " + token;
                    return false;
                }
                die->modifier = token[sign] == '-' ? -magnitude : magnitude;
            }

            const size_t d = body.find('d');
            if (d == std::string::npos || body.find('d', d + 1) != std::string::npos) {
                if (error != nullptr) *error = "format NdM required: " + token;
                return false;
            }
            if (d > 0 && !ParseNumber(body.substr(0, d), &die->count)) {
                if (error != nullptr) *error = "bad count: " + token;
                return false;
            }
            if (!ParseNumber(body.substr(d + 1), &die->sides) || die->sides < 1) {
                if (error != nullptr) *error = "bad sides: " + token;
                return false;
            }
            return true;
        }

    } 

    // "2d6+2,3d10" -> vector<Dice>
    inline bool Parse(const std::string& spec, std::vector<Dice>* pool,
                                               std::string* error) {
        if (pool == nullptr) return false;
        std::vector<Dice> parsed;

        size_t start = 0;
        while (start <= spec.size()) {
            const size_t comma = spec.find(',', start);
            std::string token = spec.substr(
                start, comma == std::string::npos ? std::string::npos : comma - start);

            const size_t begin = token.find_first_not_of(" \t\r\n");
            const size_t end = token.find_last_not_of(" \t\r\n");
            token = begin == std::string::npos ? "" : token.substr(begin, end - begin + 1);

            if (!token.empty()) {
                Dice die;
                if (!internal::ParseGroup(token, &die, error)) return false;
                parsed.push_back(die);
            }
            if (comma == std::string::npos) break;
            start = comma + 1;
        }

        if (parsed.empty()) {
            if (error != nullptr) *error = "empty spec";
            return false;
        }
        *pool = parsed;
        return true;
    }

   
    inline int RollDie(const Dice& die) {
        if (die.sides < 1 || die.count < 0) {
            throw std::invalid_argument("RollDie: bad dice");
        }
        std::uniform_int_distribution<int> distribution(1, die.sides);
        int sum = die.modifier;
        for (int i = 0; i < die.count; ++i) sum += distribution(internal::Engine());
        return sum;
    }

    inline int RollDice(const std::vector<Dice>& pool) {
        int total = 0;
        for (const Dice& die : pool) total += RollDie(die);
        return total;
    }

}  

#endif 