#include "hummurabi_game.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace hammurabi {
    namespace {

        constexpr const char* kSavePath = "save.txt";

        // Значение, которое игрок вводит вместо любого количества, чтобы
        // сохранить игру и выйти.
        constexpr int kExitCode = -1;

        // Склонение слова «год» для итогового отчёта.
        std::string YearsWord(int years) {
            const int last_two = years % 100;
            const int last_one = years % 10;
            if (last_two >= 11 && last_two <= 14) return "лет";
            if (last_one == 1) return "год";
            if (last_one >= 2 && last_one <= 4) return "года";
            return "лет";
        }

        // Склонение существительных после числительных.
        std::string PeopleWord(int count) {
            const int last_two = count % 100;
            const int last_one = count % 10;
            if (last_two >= 11 && last_two <= 14) return "человек";
            if (last_one >= 2 && last_one <= 4) return "человека";
            return "человек";
        }

        std::string BushelWord(int count) {
            const int last_two = count % 100;
            const int last_one = count % 10;
            if (last_two >= 11 && last_two <= 14) return "бушелей";
            if (last_one == 1) return "бушель";
            if (last_one >= 2 && last_one <= 4) return "бушеля";
            return "бушелей";
        }

        std::string AcreWord(int count) {
            const int last_two = count % 100;
            const int last_one = count % 10;
            if (last_two >= 11 && last_two <= 14) return "акров";
            if (last_one == 1) return "акр";
            if (last_one >= 2 && last_one <= 4) return "акра";
            return "акров";
        }

    } 

    Random::Random(unsigned seed) : engine_(seed) {}

    int Random::UniformInt(int lo, int hi) {
        std::uniform_int_distribution<int> dist(lo, hi);
        return dist(engine_);
    }

    double Random::UniformDouble(double lo, double hi) {
        std::uniform_real_distribution<double> dist(lo, hi);
        return dist(engine_);
    }

    bool Random::Chance(double probability) {
        return UniformDouble(0.0, 1.0) < probability;
    }

    Game::Game(std::istream& in, std::ostream& out, unsigned seed)
        : in_(in), out_(out), rng_(seed) {}

    // вывод
    void Game::PrintYearReport() const {
        out_ << "\nМой повелитель, соизволь поведать тебе\n";
        out_ << "в году " << state_.year << " твоего высочайшего правления\n";

        if (state_.died_last_year > 0) {
            out_ << state_.died_last_year << ' '
                 << PeopleWord(state_.died_last_year)
                 << (state_.died_last_year == 1 ? " умер" : " умерли")
                 << " с голоду";
            if (state_.arrived_last_year > 0) {
                out_ << ", и ";
            } else {
                out_ << ";\n";
            }
        }
        if (state_.arrived_last_year > 0) {
            out_ << state_.arrived_last_year << ' '
                 << PeopleWord(state_.arrived_last_year)
                 << (state_.arrived_last_year == 1 ? " прибыл" : " прибыли")
                 << " в наш великий город;\n";
        }
        if (state_.plague_last_year) {
            out_ << "Чума уничтожила половину населения;\n";
        }

        out_ << "Население города сейчас составляет " << state_.population << ' '
             << PeopleWord(state_.population) << ";\n";

        if (state_.harvested_last_year > 0) {
            out_ << "Мы собрали " << state_.harvested_last_year << ' '
                 << BushelWord(state_.harvested_last_year)
                 << " пшеницы, по ";
            if (state_.harvest_per_acre_last_year == 1) {
                out_ << "1 бушулю";
            } else {
                out_ << state_.harvest_per_acre_last_year << ' '
                     << BushelWord(state_.harvest_per_acre_last_year);
            }
            out_ << " с акра;\n";
        }
        if (state_.rat_loss_last_year > 0) {
            out_ << "Крысы истребили " << state_.rat_loss_last_year << ' '
                 << BushelWord(state_.rat_loss_last_year)
                 << " пшеницы, оставив " << state_.grain << ' '
                 << BushelWord(state_.grain) << " в амбарах;\n";
        }

        out_ << "Город сейчас занимает " << state_.acres << ' '
             << AcreWord(state_.acres) << ";\n";
        out_ << "1 акр земли стоит сейчас " << land_price_ << ' '
             << BushelWord(land_price_) << ".\n";
        out_ << "\nЧто пожелаешь, повелитель?\n";
    }

    void Game::PrintFinalReport() const {
        const int years_played = std::min(state_.year, kTotalYears);
        const double average_famine_percent = AverageFaminePercent();
        const double acres_per_citizen = AcresPerCitizen();

        out_ << "\n===============================================\n";
        out_ << "Итоги " << years_played << ' ' << YearsWord(years_played)
             << " правления:\n";
        out_ << "  Среднегодовой процент умерших от голода: "
             << std::fixed << std::setprecision(2)
             << average_famine_percent << "%\n";
        out_ << "  Акров земли на одного жителя: "
             << std::setprecision(2) << acres_per_citizen << "\n";
        out_ << "===============================================\n";

        const bool bad = famine_disaster_ || state_.population == 0 ||
                         (average_famine_percent > 33.0 && acres_per_citizen < 7.0);
        const bool mediocre = average_famine_percent > 10.0 && acres_per_citizen < 9.0;
        const bool good = average_famine_percent > 3.0 && acres_per_citizen < 10.0;

        if (bad) {
            out_ << "Из-за вашей некомпетентности в управлении, народ устроил бунт, "
                    "и изгнал вас из города. Теперь вы вынуждены влачить жалкое "
                    "существование в изгнании.\n";
        } else if (mediocre) {
            out_ << "Вы правили железной рукой, подобно Нерону и Ивану Грозному. "
                    "Народ вздохнул с облегчением, и никто больше не желает видеть "
                    "вас правителем.\n";
        } else if (good) {
            out_ << "Вы справились вполне неплохо, у вас, конечно, есть "
                    "недоброжелатели, но многие хотели бы увидеть вас во главе "
                    "города снова.\n";
        } else {
            out_ << "Фантастика! Карл Великий, Дизраэли и Джефферсон вместе не "
                    "справились бы лучше.\n";
        }
    }

    // ввод

    std::optional<int> Game::ReadQuantity(const std::string& prompt) {
        while (true) {
            out_ << prompt;
            out_.flush();

            std::string line;
            if (!std::getline(in_, line)) {
                return std::nullopt;
            }

            int value = 0;
            std::istringstream parser(line);
            if (!(parser >> value)) {
                out_ << "О, повелитель, введи целое число.\n";
                continue;
            }
            parser >> std::ws;
            if (!parser.eof()) {
                out_ << "О, повелитель, введи целое число.\n";
                continue;
            }
            if (value == kExitCode) {
                return value;  
            }
            if (value < 0) {
                out_ << "О, повелитель, введи неотрицательное число "
                        "или -1 для выхода.\n";
                continue;
            }
            return value;
        }
    }

    std::optional<TurnInput> Game::ReadTurn() {
        TurnInput turn;

        const auto buy = ReadQuantity(
            "Сколько акров земли повелеваешь купить? ");
        if (!buy || *buy == kExitCode) return std::nullopt;
        turn.acres_to_buy = *buy;

        const auto sell = ReadQuantity(
            "Сколько акров земли повелеваешь продать? ");
        if (!sell || *sell == kExitCode) return std::nullopt;
        turn.acres_to_sell = *sell;

        const auto eat = ReadQuantity(
            "Сколько бушелей пшеницы повелеваешь съесть? ");
        if (!eat || *eat == kExitCode) return std::nullopt;
        turn.grain_to_eat = *eat;

        const auto sow = ReadQuantity(
            "Сколько акров земли повелеваешь засеять? ");
        if (!sow || *sow == kExitCode) return std::nullopt;
        turn.acres_to_sow = *sow;

        return turn;
    }

    bool Game::AskContinueSavedGame() {
        while (true) {
            out_ << "Найдено сохранение. Продолжить прошлую игру? (y/n): ";
            out_.flush();

            std::string line;
            if (!std::getline(in_, line)) return false;

            if (!line.empty()) {
                const char c = static_cast<char>(
                    std::tolower(static_cast<unsigned char>(line[0])));
                if (c == 'y') return true;
                if (c == 'n') return false;
            }
            out_ << "Пожалуйста, ответь y или n.\n";
        }
    }

    // логика раунда

    TurnValidation Game::ValidateTurn(const TurnInput& turn) const {
        if (turn.acres_to_buy > 0 && turn.acres_to_sell > 0) {
            return {false,
                    "Нельзя одновременно покупать и продавать землю."};
        }
        if (turn.acres_to_sell > state_.acres) {
            return {false,
                    "У города нет столько земли для продажи."};
        }

        const long long cost =
            static_cast<long long>(turn.acres_to_buy) * land_price_;
        if (cost > state_.grain) {
            return {false,
                    "У нас не хватает пшеницы, чтобы заплатить за покупку."};
        }

        const long long grain_after_trade =
            static_cast<long long>(state_.grain)
            - cost
            + static_cast<long long>(turn.acres_to_sell) * land_price_;
        if (turn.grain_to_eat > grain_after_trade) {
            return {false,
                    "У нас не хватит пшеницы на еду после торговли землёй."};
        }

        const long long seed_cost = static_cast<long long>(
            std::llround(turn.acres_to_sow * kGrainPerAcreSeed));
        const long long grain_after_food = grain_after_trade - turn.grain_to_eat;
        if (seed_cost > grain_after_food) {
            return {false,
                    "У нас не хватит пшеницы на семена."};
        }

        const int acres_after_trade =
            state_.acres + turn.acres_to_buy - turn.acres_to_sell;
        if (turn.acres_to_sow > acres_after_trade) {
            return {false,
                    "У города нет столько земли, чтобы засеять её пшеницей."};
        }

        const long long max_sowable =
            static_cast<long long>(state_.population) * kAcresPerCitizen;
        if (turn.acres_to_sow > max_sowable) {
            return {false,
                    "У нас не хватит людей, чтобы обработать столько земли."};
        }

        return {true, {}};
    }

    void Game::ApplyTurn(const TurnInput& turn) {
        const int population_before = state_.population;

        const long long cost =
            static_cast<long long>(turn.acres_to_buy) * land_price_;
        const long long revenue =
            static_cast<long long>(turn.acres_to_sell) * land_price_;

        state_.grain = static_cast<int>(
            static_cast<long long>(state_.grain) - cost + revenue);
        state_.acres += turn.acres_to_buy - turn.acres_to_sell;

        state_.grain -= turn.grain_to_eat;
        const int seed_cost = static_cast<int>(
            std::llround(turn.acres_to_sow * kGrainPerAcreSeed));
        state_.grain -= seed_cost;

        // Урожай: каждый засеянный акр даёт от 1 до 6 бушелей.
        const int yield_per_acre =
            rng_.UniformInt(kHarvestMin, kHarvestMax);
        const long long harvested =
            static_cast<long long>(turn.acres_to_sow) * yield_per_acre;
        state_.harvested_last_year = static_cast<int>(harvested);
        state_.harvest_per_acre_last_year = yield_per_acre;
        state_.grain += state_.harvested_last_year;

        // Крысы съедают до 7% от всего объёма, что есть в амбарах.
        const double rat_rate = rng_.UniformDouble(0.0, kRatLossMaxRate);
        const int rat_loss = static_cast<int>(state_.grain * rat_rate);
        state_.rat_loss_last_year = rat_loss;
        state_.grain = std::max(0, state_.grain - rat_loss);

        // Кормление: каждому нужно по 20 бушелей.
        const long long required_food =
            static_cast<long long>(population_before) * kGrainPerCitizen;
        int died_from_hunger = 0;
        if (turn.grain_to_eat < required_food) {
            const long long shortfall = required_food - turn.grain_to_eat;
            // Каждому, кому не хватило еды, не хватает и жизни: доля
            // умерших считается от населения на начало года.
            died_from_hunger = static_cast<int>(
                std::min<long long>(population_before,
                                    (shortfall + kGrainPerCitizen - 1) /
                                        kGrainPerCitizen));
        }

        // Новые граждане
        const int base_newcomers =
            died_from_hunger / 2
            + static_cast<int>((5 - yield_per_acre) *
              static_cast<long long>(state_.grain) / 600) + 1;
        const int newcomers =
            std::clamp(base_newcomers, 0, kNewcomersMax);

        state_.population -= died_from_hunger;
        state_.population += newcomers;

        // Чума: 15% шанс на раунд.
        const bool plague = rng_.Chance(kPlagueChance);
        if (plague) {
            state_.population /= 2;
        }

        state_.died_last_year = died_from_hunger;
        state_.arrived_last_year = newcomers;
        state_.plague_last_year = plague;

        state_.total_died += died_from_hunger;
        state_.total_population_years += population_before;

        famine_disaster_ = died_from_hunger >
                           population_before * kFamineLoseThreshold;
    }

    bool Game::GameOverByFamine() const {
        return state_.population == 0 || famine_disaster_;
    }

    void Game::AdvanceYear() {
        ++state_.year;
        land_price_ = rng_.UniformInt(kLandPriceMin, kLandPriceMax);
    }

    // статистика

    double Game::AverageFaminePercent() const {
        if (state_.total_population_years == 0) return 0.0;
        return 100.0 * state_.total_died / state_.total_population_years;
    }

    double Game::AcresPerCitizen() const {
        return state_.population > 0
               ? static_cast<double>(state_.acres) / state_.population
               : 0.0;
    }

    // сохранение

    bool Game::SaveToFile() const {
        std::ofstream out(kSavePath);
        if (!out) {
            out_ << "Не удалось сохранить прогресс.\n";
            return false;
        }
        out << state_.year << ' '
            << state_.population << ' '
            << state_.grain << ' '
            << state_.acres << ' '
            << state_.died_last_year << ' '
            << state_.arrived_last_year << ' '
            << (state_.plague_last_year ? 1 : 0) << ' '
            << state_.harvested_last_year << ' '
            << state_.harvest_per_acre_last_year << ' '
            << state_.rat_loss_last_year << ' '
            << state_.total_died << ' '
            << state_.total_population_years << ' '
            << land_price_ << '\n';
        out.close();
        if (!out) {
            out_ << "Не удалось сохранить прогресс.\n";
            return false;
        }
        out_ << "Прогресс сохранён в " << kSavePath << ".\n";
        return true;
    }

    bool Game::LoadFromFile(CityState* state) {
        std::ifstream in(kSavePath);
        if (!in) return false;

        CityState loaded;
        int plague = 0;
        int saved_land_price = 0;
        if (!(in >> loaded.year >> loaded.population >> loaded.grain
                 >> loaded.acres >> loaded.died_last_year
                 >> loaded.arrived_last_year >> plague
                 >> loaded.harvested_last_year >> loaded.harvest_per_acre_last_year
                 >> loaded.rat_loss_last_year >> loaded.total_died
                 >> loaded.total_population_years >> saved_land_price)) {
            return false;
        }

        // Проверяем правдоподобность сохранения, чтобы битый файл не
        // превратился в отрицательное население или отрицательный урожай.
        if (loaded.year < 1 || loaded.year > kTotalYears ||
            loaded.population < 0 || loaded.grain < 0 || loaded.acres < 0 ||
            loaded.died_last_year < 0 || loaded.arrived_last_year < 0 ||
            loaded.harvested_last_year < 0 ||
            loaded.harvest_per_acre_last_year < 0 ||
            loaded.rat_loss_last_year < 0 || loaded.total_died < 0 ||
            loaded.total_population_years < 0 || saved_land_price < kLandPriceMin ||
            saved_land_price > kLandPriceMax) {
            return false;
        }

        loaded.plague_last_year = (plague != 0);
        *state = loaded;
        land_price_ = saved_land_price;
        return true;
    }

    // основной цикл

    int Game::Run() {
        bool resumed = false;

        std::ifstream probe(kSavePath);
        const bool has_save = probe.good();
        probe.close();

        if (has_save) {
            if (AskContinueSavedGame()) {
                CityState loaded;
                if (LoadFromFile(&loaded)) {
                    state_ = loaded;
                    resumed = true;
                    out_ << "Продолжаем с " << state_.year
                         << "-го года правления.\n";
                } else {
                    out_ << "Сохранение повреждено, начинаем заново.\n";
                }
            }
        }

        if (!resumed) {
            std::remove(kSavePath);
            state_ = CityState{};
            land_price_ = rng_.UniformInt(kLandPriceMin, kLandPriceMax);
        }

        while (state_.year <= kTotalYears) {
            PrintYearReport();

            out_ << "Для сохранения и выхода из игры введи [-1] "
                    "вместо любого количества.\n";

            const auto turn = ReadTurn();
            if (!turn) {
                SaveToFile();
                return 0;
            }

            const TurnValidation validation = ValidateTurn(*turn);
            if (!validation.ok) {
                out_ << "\nО, повелитель, пощади нас! " << validation.message
                     << '\n';
                out_ << "У нас только " << state_.population << ' '
                     << PeopleWord(state_.population) << ", " << state_.grain
                     << ' ' << BushelWord(state_.grain) << " пшеницы и "
                     << state_.acres << ' ' << AcreWord(state_.acres)
                     << " земли!\n";
                continue;
            }

            ApplyTurn(*turn);

            if (GameOverByFamine()) {
                if (famine_disaster_) {
                    out_ << "\nСлишком много людей погибло от голода. "
                            "Правление окончено.\n";
                } else {
                    out_ << "\nГород обезлюдел. Правление окончено.\n";
                }
                break;
            }

            AdvanceYear();
        }

        PrintFinalReport();

        std::remove(kSavePath);
        return 0;
    }

}  