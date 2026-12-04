#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>

struct City {
    int year = 1;
    int people = 100;
    int land = 1000;
    double wheat = 2800;
    int price = 0;
    double percentSum = 0;

    int starved = 0;
    int arrived = 0;
    bool plague = false;
    int yield = 0;
    int harvest = 0;
    int rats = 0;
};

const char saveFile[] = "hammurabi.save";

int draw(int low, int high) {
    static std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> numbers(low, high);
    return numbers(generator);
}

int ask(const char* question, int maximum, const char* warning) {
    std::string line;
    while (true) {
        std::cout << question << ' ';
        if (!std::getline(std::cin, line)) {
            return -1;
        }
        std::istringstream input(line);
        int value;
        char extra;
        if (!(input >> value) || (input >> extra) || value < 0) {
            std::cout << "Введи целое число от 0\n";
        } else if (value > maximum) {
            std::cout << warning << '\n';
        } else {
            return value;
        }
    }
}

bool load(std::istream& file, City& city) {
    file >> city.year >> city.people >> city.land >> city.wheat
         >> city.price >> city.percentSum;
    file >> city.starved >> city.arrived >> city.plague
         >> city.yield >> city.harvest >> city.rats;
    return file && city.year >= 1 && city.year <= 10
           && city.people > 0 && city.people <= 550
           && city.land >= 0 && city.land <= 1000000
           && city.wheat >= 0 && city.wheat <= 10000000
           && city.price >= 17 && city.price <= 26;
}

bool save(const City& city) {
    const char temporary[] = "hammurabi.save.tmp";
    std::ofstream file(temporary);
    file << std::setprecision(17)
         << city.year << ' ' << city.people << ' ' << city.land << ' '
         << city.wheat << ' ' << city.price << ' ' << city.percentSum << '\n'
         << city.starved << ' ' << city.arrived << ' ' << city.plague << ' '
         << city.yield << ' ' << city.harvest << ' ' << city.rats << '\n';
    file.close();
    if (!file || std::rename(temporary, saveFile) != 0) {
        std::cerr << "Сохранить игру не вышло\n";
        return false;
    }
    std::cout << "Игра сохранена\n";
    return true;
}

void report(const City& city) {
    if (city.yield > 0) {
        if (city.starved > 0) {
            std::cout << "Умерли от голода: " << city.starved << '\n';
        }
        if (city.arrived > 0) {
            std::cout << "Прибыли в город: " << city.arrived << '\n';
        }
        if (city.plague) {
            std::cout << "Чума унесла половину населения.\n";
        } else {
            std::cout << "Чумы не было.\n";
        }
        std::cout << "Собрали бушелей: " << city.harvest << ", с акра: " << city.yield << '\n';
        std::cout << "Крысы съели бушелей: " << city.rats << '\n';
    }
    std::cout << "Жители: " << city.people << '\n'
              << "Акров земли: " << city.land << '\n'
              << "Бушелей в амбаре: " << city.wheat << '\n';
}

bool takeOrders(City& city, int& food, int& acres) {
    int affordable = static_cast<int>(city.wheat / city.price);
    int buy = ask("Сколько акров купить?", affordable, "На покупку нехватает зерна");
    if (buy < 0) {
        return false;
    }
    int sell = ask("Сколько акров продать?", city.land + buy, "Столько земли у нас нет");
    if (sell < 0) {
        return false;
    }
    int land = city.land + buy - sell;
    double wheat = city.wheat + (sell - buy) * city.price;
    food = ask("Сколько бушелей на еду?", static_cast<int>(wheat), "В амбаре меньше зерна");
    if (food < 0) {
        return false;
    }
    wheat -= food;
    int acresFromSeed = static_cast<int>(wheat * 2);
    int maxAcres = std::min({land, city.people * 10, acresFromSeed});
    acres = ask("Сколько акров засеять?", maxAcres, "Не хватает земли, зерна или людей");
    if (acres < 0) {
        return false;
    }
    city.land = land;
    city.wheat = wheat - acres * 0.5;
    return true;
}

bool finishYear(City& city, int food, int acres) {
    int startingPeople = city.people;
    city.starved = std::max(0, startingPeople - food / 20);
    city.percentSum += 100.0 * city.starved / startingPeople;
    city.people -= city.starved;
    if (100 * city.starved > 45 * startingPeople) {
        std::cout << "Умерли от голода: " << city.starved << " из " << startingPeople
                  << ". Народ сверг правителя.\n";
        return false;
    }

    city.yield = draw(1, 6);
    city.harvest = acres * city.yield;
    city.wheat += city.harvest;
    city.rats = draw(0, static_cast<int>(city.wheat * 7 / 100));
    city.wheat -= city.rats;

    double newcomers = city.starved / 2.0 + (5 - city.yield) * city.wheat / 600 + 1;
    city.arrived = std::clamp(static_cast<int>(newcomers), 0, 50);
    city.people += city.arrived;
    city.plague = draw(1, 100) <= 15;
    if (city.plague) {
        city.people /= 2;
    }
    if (city.people == 0) {
        std::cout << "В городе не осталось жителей. Игра окончена.\n";
        return false;
    }
    return true;
}

void printScore(const City& city) {
    double percent = city.percentSum / 10;
    double landPerPerson = static_cast<double>(city.land) / city.people;
    std::cout << std::fixed << std::setprecision(2)
              << "Среднегодовая смертность от голода: " << percent << "%\n"
              << "Акров на жителя: " << landPerPerson << '\n';
    if (percent > 33 && landPerPerson < 7) {
        std::cout << "Плохо. Из-за вашей некомпетентности в управлении народ устроил бунт "
                     "и изгнал вас из города. Теперь вы вынуждены влачить жалкое существование в изгнании.\n";
    } else if (percent > 10 && landPerPerson < 9) {
        std::cout << "Удовлетворительно. Вы правили железной рукой, подобно Нерону и Ивану Грозному. "
                     "Народ вздохнул с облегчением, и никто больше не желает видеть вас правителем.\n";
    } else if (percent > 3 && landPerPerson < 10) {
        std::cout << "Хорошо. Вы справились вполне неплохо. У вас, конечно, есть недоброжелатели, "
                     "но многие хотели бы увидеть вас во главе города снова.\n";
    } else {
        std::cout << "Отлично! Карл Великий, Дизраэли и Джефферсон вместе не справились бы лучше.\n";
    }
}

int main() {
    City city;
    std::ifstream file(saveFile);
    if (file) {
        int choice = ask("1 — продолжить, 0 — начать заново", 1, "Введи 0 или 1");
        if (choice < 0) {
            return 0;
        }
        if (choice == 1 && !load(file, city)) {
            std::cerr << "Сохрание не читается. Запусти игру снова и выбери 0\n";
            return 1;
        }
        file.close();
    }
    if (city.price == 0) {
        city.price = draw(17, 26);
    }
    while (true) {
        std::cout << "\nМой повелитель, соизволь поведать тебе. Год " << city.year << "\n";
        report(city);
        std::cout << "Цена акра в бушелях: " << city.price << '\n';
        int play = ask("1 — сделать ход, 0 — сохранить и выйти", 1, "Введи 0 или 1");
        int food, acres;
        if (play != 1 || !takeOrders(city, food, acres)) {
            return save(city) ? 0 : 1;
        }
        if (!finishYear(city, food, acres)) {
            break;
        }
        if (city.year == 10) {
            std::cout << "\nИтоги десятого года\n";
            report(city);
            printScore(city);
            break;
        }
        ++city.year;
        city.price = draw(17, 26);
    }
    if (std::remove(saveFile) != 0 && errno != ENOENT) {
        std::cerr << "Не удалось удалить сохранение завершённой игры.\n";
        return 1;
    }
    return 0;
}
