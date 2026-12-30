// Лабораторная работа 2. Многопоточность на std::thread (C++)
// Задание: заполнить 30000 векторов по 100 целых чисел в диапазоне [-1000, 1000].
// В отдельных потоках найти сумму элементов каждого вектора.
// Сравнить время выполнения при 1, 2 и 4 потоках.
//
// Условия:
//  1) Используются контейнеры std::vector / std::string.
//  2) Вывод не содержит "перемешанных" частей из разных потоков:
//     каждый поток пишет только в свой буфер (std::ostringstream),
//     вывод на экран выполняется главным потоком после join().
//  3) Время измеряется ТОЛЬКО на этапе подсчёта сумм
//     (заполнение массивов и вывод не учитываются).
//  4) Оптимальность: данные делятся между потоками на непересекающиеся
//     диапазоны индексов; потоки не трогают чужие данные и не синхронизируются
//     лишний раз (общая запись отсутствует -> мьютексы не нужны).

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <numeric>
#include <iomanip>

static const int NUM_VECTORS   = 30000; // количество векторов
static const int VEC_SIZE      = 100;   // элементов в векторе
static const int VALUE_MIN     = -1000;
static const int VALUE_MAX     =  1000;


using Sums   = std::vector<long long>;                 // суммы по каждому вектору

// Потокобезопасно: каждый поток работает со своим диапазоном [begin, end)
// и пишет только в свой слот массива sums (разные индексы -> гонок нет).
// Векторы одного потока склеены в один непрерывный блок памяти
// (flat.data() + begin*VEC_SIZE) — последовательный доступ без промахов кэша.
long long sumRange(const std::vector<int>& flat, Sums& sums, int begin, int end)
{
    long long localTotal = 0;
    for (int i = begin; i < end; ++i) {
        const int* p = flat.data() + static_cast<size_t>(i) * VEC_SIZE;
        long long s = std::accumulate(p, p + VEC_SIZE, 0LL);
        sums[i] = s;
        localTotal += s;
    }
    return localTotal;
}

// Запуск задачи на nthreads потоков, возвращает время выполнения (мс).
double runWithThreads(const std::vector<int>& flat, Sums& sums,
                      int nthreads, long long& totalOut)
{
    const int chunk = NUM_VECTORS / nthreads;      // непересекающиеся диапазоны
    std::vector<std::thread> threads;
    std::vector<long long> partials(nthreads, 0);
    threads.reserve(nthreads);

    auto t0 = std::chrono::steady_clock::now();    // ЗАМЕР НАЧИНАЕТСЯ ЗДЕСЬ

    for (int t = 0; t < nthreads; ++t) {
        int begin = t * chunk;
        int end   = (t == nthreads - 1) ? NUM_VECTORS : begin + chunk;
        threads.emplace_back([&, t, begin, end] {
            partials[t] = sumRange(flat, sums, begin, end);
        });
    }
    for (auto& th : threads) th.join();

    auto t1 = std::chrono::steady_clock::now();    // ЗАМЕР ОКОНЧЕН ЗДЕСЬ
    totalOut = std::accumulate(partials.begin(), partials.end(), 0LL);
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

int main()
{
    // --- Заполнение исходных данных (время НЕ учитывается) ---
    // Храним "плоско": 30000 векторов по 100 чисел в одном std::vector<int>.
    std::vector<int> flat(static_cast<size_t>(NUM_VECTORS) * VEC_SIZE);
    std::mt19937 rng(42); // фиксированное семя для воспроизводимости
    std::uniform_int_distribution<int> dist(VALUE_MIN, VALUE_MAX);
    for (auto& x : flat)
        x = dist(rng);

    Sums sums(NUM_VECTORS);

    std::cout << "Lab 2: sum of " << NUM_VECTORS << " vectors of "
              << VEC_SIZE << " ints, threads = 1/2/4\n\n";

    const int threadCounts[] = {1, 2, 4};
    double timeByThreads[5] = {0, 0, 0, 0, 0};
    long long total = 0;

    for (int nt : threadCounts) {
        double ms = runWithThreads(flat, sums, nt, total);
        timeByThreads[nt] = ms;

        // Формируем вывод в ЛОКАЛЬНЫЙ строковый поток и печатаем одной строкой —
        // так части вывода разных прогонов не могут перемешаться.
        std::ostringstream out;
        out << std::fixed << std::setprecision(3)
            << "threads=" << nt
            << "  time=" << ms << " ms"
            << "  total_sum=" << total;
        if (nt > 1)
            out << "  speedup_vs_1_thread=" << std::setprecision(2)
                << timeByThreads[1] / ms;
        std::cout << out.str() << "\n";
    }

    return 0;
}
