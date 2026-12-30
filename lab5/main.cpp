// Лабораторная работа 5. OpenMP (C++)
// Задание (по варианту лабы 2): 30000 векторов по 100 целых чисел [-1000, 1000],
// найти сумму элементов каждого вектора.
//   Вариант 1: только #pragma omp parallel (без omp for) — диапазоны индексов
//              делим вручную через omp_get_thread_num()/omp_get_num_threads().
//   Вариант 2: #pragma omp parallel + #pragma omp for — распределение итераций
//              делает OpenMP (schedule(static) для минимизации накладных расходов).
// Время измеряется без учёта заполнения данных и вывода.
// Вывод формируется в однопоточной секции (после барьера implicit barrier),
// поэтому части вывода разных потоков не перемешиваются.

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>
#include <random>
#include <numeric>
#include <iomanip>
#include <omp.h>

static const int NUM_VECTORS = 30000; // количество векторов
static const int VEC_SIZE    = 100;   // элементов в векторе

using Sums = std::vector<long long>;

// ---------------------------------------------------------------
// 1) ТОЛЬКО #pragma omp parallel (без omp for)
// ---------------------------------------------------------------
double runManualPartition(const std::vector<int>& flat, Sums& sums,
                          int nthreads, long long& totalOut)
{
    double bestMs = 0.0;

    // Прогрев пула потоков OpenMP: первый вход в параллельную секцию
    // создаёт нити, и без прогрева этот (однократный) расход попал бы в замер.
    #pragma omp parallel num_threads(nthreads)
    { }

    auto t0 = std::chrono::steady_clock::now();    // ЗАМЕР НАЧИНАЕТСЯ ЗДЕСЬ

    #pragma omp parallel num_threads(nthreads)
    {
        const int tid     = omp_get_thread_num();
        const int nthr    = omp_get_num_threads();
        const int chunk   = NUM_VECTORS / nthr;
        const int begin   = tid * chunk;
        const int end     = (tid == nthr - 1) ? NUM_VECTORS : begin + chunk;

        long long localTotal = 0;
        for (int i = begin; i < end; ++i) {
            const int* p = flat.data() + static_cast<size_t>(i) * VEC_SIZE;
            long long s  = std::accumulate(p, p + VEC_SIZE, 0LL);
            sums[i] = s;              // запись в свой слот -> гонок нет
            localTotal += s;
        }

        // Слияние частичных сумм без мьютекса: атомарное сложение
        #pragma omp atomic
        totalOut += localTotal;
    }   // здесь implicit barrier

    auto t1 = std::chrono::steady_clock::now();
    bestMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return bestMs;
}

// ---------------------------------------------------------------
// 2) #pragma omp parallel + #pragma omp for
// ---------------------------------------------------------------
// Возвращает время выполнения цикла в миллисекундах (замер — только
// вокруг параллельного цикла, без заполнения данных и вывода).
double runOmpFor(const std::vector<int>& flat, Sums& sums,
                 int nthreads, long long& totalOut)
{
    totalOut = 0;

    // Прогрев пула потоков (см. комментарий в runManualPartition).
    #pragma omp parallel num_threads(nthreads)
    { }

    auto t0 = std::chrono::steady_clock::now();   // ЗАМЕР НАЧИНАЕТСЯ ЗДЕСЬ

    #pragma omp parallel for schedule(static) num_threads(nthreads) reduction(+:totalOut)
    for (int i = 0; i < NUM_VECTORS; ++i) {
        const int* p = flat.data() + static_cast<size_t>(i) * VEC_SIZE;
        long long s  = std::accumulate(p, p + VEC_SIZE, 0LL);
        sums[i] = s;          // запись в свой слот -> гонок нет
        totalOut += s;        // учтено reduction
    }

    auto t1 = std::chrono::steady_clock::now();   // ЗАМЕР ОКОНЧЕН ЗДЕСЬ
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

int main()
{
    // --- Заполнение данных (время НЕ учитывается) ---
    std::vector<int> flat(static_cast<size_t>(NUM_VECTORS) * VEC_SIZE);
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(-1000, 1000);
    for (auto& x : flat) x = dist(rng);

    Sums sums(NUM_VECTORS);

    std::cout << "Lab 5: OpenMP, " << NUM_VECTORS << " vectors x "
              << VEC_SIZE << " ints\n";
    std::cout << "max threads available: " << omp_get_max_threads() << "\n\n";

    const int threadCounts[] = {1, 2, 4};
    double tManual[5] = {0}, tFor[5] = {0};

    for (int nt : threadCounts) {
        // --- способ 1: только parallel ---
        long long total1 = 0;
        double ms1 = runManualPartition(flat, sums, nt, total1);
        tManual[nt] = ms1;

        // --- способ 2: parallel + for ---
        std::fill(sums.begin(), sums.end(), 0);
        long long total2 = 0;
        double ms2 = runOmpFor(flat, sums, nt, total2);
        tFor[nt] = ms2;

        std::ostringstream out;
        out << std::fixed << std::setprecision(3)
            << "threads=" << nt
            << " | omp parallel only: time=" << ms1 << " ms, total=" << total1
            << " | omp parallel+for:  time=" << ms2 << " ms, total=" << total2;
        if (nt > 1)
            out << " | speedup(parallel+for vs 1thr)=" << std::setprecision(2)
                << tFor[1] / ms2;
        std::cout << out.str() << "\n";
    }

    return 0;
}
