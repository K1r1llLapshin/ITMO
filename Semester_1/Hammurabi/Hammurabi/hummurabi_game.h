#ifndef HAMMURABI_GAME_H_
#define HAMMURABI_GAME_H_

#include <iosfwd>
#include <optional>
#include <random>
#include <string>

namespace hammurabi {

    // Экономические коэффициенты, скрытые от игрока.
    constexpr int kStartPopulation = 100;
    constexpr int kStartGrain = 2800;
    constexpr int kStartAcres = 1000;

    constexpr int kTotalYears = 10;
    constexpr int kGrainPerCitizen = 20;   
    constexpr int kAcresPerCitizen = 10;   
    constexpr double kGrainPerAcreSeed = 0.5;

    constexpr int kLandPriceMin = 17;
    constexpr int kLandPriceMax = 26;
    constexpr int kHarvestMin = 1;
    constexpr int kHarvestMax = 6;

    constexpr double kRatLossMaxRate = 0.07;
    constexpr double kPlagueChance = 0.15;
    constexpr int kNewcomersMax = 50;

    constexpr double kFamineLoseThreshold = 0.45;

    // Текущее состояние города.
    struct CityState {
        int year = 1;
        int population = kStartPopulation;
        int grain = kStartGrain;
        int acres = kStartAcres;

        // Состояние на конец раунда
        int died_last_year = 0;
        int arrived_last_year = 0;
        bool plague_last_year = false;
        int harvested_last_year = 0;
        int harvest_per_acre_last_year = 0;
        int rat_loss_last_year = 0;

        // Накопители для финальной статистики.
        int total_died = 0;
        int total_population_years = 0;
    };

    // Генератор случайных чисел с фиксированным интерфейсом, чтобы
    // игровая логика не зависела от конкретного распределения.
    class Random {
    public:
        explicit Random(unsigned seed);
        int UniformInt(int lo, int hi);
        double UniformDouble(double lo, double hi);
        bool Chance(double probability);

    private:
        std::mt19937 engine_;
    };

    // Ввод одного хода
    struct TurnInput {
        int acres_to_buy = 0;
        int acres_to_sell = 0;
        int grain_to_eat = 0;
        int acres_to_sow = 0;
    };

    // Результат проверки ввода: либо ход валиден, либо текст ошибки.
    struct TurnValidation {
        bool ok = false;
        std::string message;  
    };

    class Game {
    public:
        Game(std::istream& in, std::ostream& out, unsigned seed);
        int Run();

    private:
        // вывод 
        void PrintYearReport() const;
        void PrintFinalReport() const;

        // ввод 
        std::optional<TurnInput> ReadTurn();
        std::optional<int> ReadQuantity(const std::string& prompt);
        bool AskContinueSavedGame();

        // логика раунда 
        TurnValidation ValidateTurn(const TurnInput& turn) const;
        void ApplyTurn(const TurnInput& turn);
        void AdvanceYear();
        bool GameOverByFamine() const;

        // сохранение
        bool SaveToFile() const;
        bool LoadFromFile(CityState* state);

        // статистика
        double AverageFaminePercent() const;
        double AcresPerCitizen() const;

        std::istream& in_;
        std::ostream& out_;
        Random rng_;
        CityState state_;
        int land_price_ = 0;
        bool famine_disaster_ = false;  // в этом году умерло больше 45% жителей
    };

} 

#endif 