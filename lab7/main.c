/*  Лабораторная работа 7. MPI (язык C)
 *  Тема: "Об издательствах".
 *
 *  Модель:
 *    - процесс 0            — писатель;
 *    - процессы 1 и 2       — издательства №1 и №2 соответственно.
 *
 *  Писатель написал 3 книги:
 *      книга 1 -> издательство 1,
 *      книга 2 -> издательство 2,
 *      книга 3 -> издательство 1.
 *  Затем он ожидает гонорары, которые могут прийти в ЛЮБОМ порядке
 *  (принимаем через MPI_ANY_SOURCE). Каждое издательство, получив книгу,
 *  выдерживает случайную задержку ("рецензирование/печать") и отправляет
 *  гонорар — случайное число от 10000 до 100000.
 *
 *  Сборка:  mpicc -O2 main.c -o lab7
 *  Запуск:  mpirun -np 3 ./lab7
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <mpi.h>

#define PUBLISHERS 2                 /* количество издательств */
#define BOOKS      3                 /* количество книг        */

/* Книга, которую писатель отправляет в издательство: номер книги. */
typedef struct {
    int book_id;      /* 1..BOOKS */
} BookMsg;

/* Гонорар, который издательство отправляет писателю. */
typedef struct {
    int book_id;      /* за какую книгу платят */
    int publisher_id; /* от какого издательства (1 или 2) */
    double amount;    /* сумма 10000..100000 */
} RoyaltyMsg;

static double random_royalty(void)
{
    /* uniform [10000, 100000] */
    double r = (double)rand() / ((double)RAND_MAX + 1.0);
    return 10000.0 + r * 90000.0;
}

static void nap_seconds(double s)
{
    struct timespec ts;
    ts.tv_sec  = (time_t)s;
    ts.tv_nsec = (long)((s - (double)ts.tv_sec) * 1e9);
    nanosleep(&ts, NULL);
}

int main(int argc, char** argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != PUBLISHERS + 1) {
        if (rank == 0)
            fprintf(stderr, "Need exactly %d processes: mpirun -np %d ./lab7\n",
                    PUBLISHERS + 1, PUBLISHERS + 1);
        MPI_Finalize();
        return 1;
    }

    /* Задаём каждому процессу свой seed, чтобы случайные числа не совпадали */
    srand((unsigned)(time(NULL) + rank * 7919));

    /* Куда идёт каждая книга: книга i (1-based) -> издательство dest[i] */
    const int dest[BOOKS] = {1, 2, 1};

    if (rank == 0) {
        /* ------------------------- ПИСАТЕЛЬ ------------------------- */
        printf("[Writer] sending books:\n");
        for (int i = 0; i < BOOKS; ++i) {
            BookMsg book;
            book.book_id = i + 1;
            MPI_Send(&book, sizeof(BookMsg), MPI_BYTE,
                     dest[i], 0, MPI_COMM_WORLD);
            printf("[Writer] book %d -> publisher %d\n",
                   book.book_id, dest[i]);
        }

        printf("[Writer] waiting for royalties...\n");

        /* Принимаем BOOKS гонораров в любом порядке */
        for (int received = 0; received < BOOKS; ++received) {
            RoyaltyMsg roy;
            MPI_Status st;
            MPI_Recv(&roy, sizeof(RoyaltyMsg), MPI_BYTE,
                     MPI_ANY_SOURCE, MPI_ANY_TAG, MPI_COMM_WORLD, &st);

            printf("I got royalty %.0f from publisher %d for book %d\n",
                   roy.amount, roy.publisher_id, roy.book_id);
        }

        printf("[Writer] all royalties received, done.\n");

    } else {
        /* ------------------------ ИЗДАТЕЛЬСТВО ----------------------- */
        int publisher_id = rank;   /* 1 или 2 */

        for (;;) {
            BookMsg book;
            MPI_Status st;
            /* Дожидаемся книги от писателя */
            MPI_Recv(&book, sizeof(BookMsg), MPI_BYTE,
                     0, 0, MPI_COMM_WORLD, &st);

            printf("[Publisher %d] received book %d, preparing payment...\n",
                   publisher_id, book.book_id);
            fflush(stdout);

            /* "Некоторое время" готовим гонорар — случайная задержка 0.5..2.5 c */
            nap_seconds(0.5 + 2.0 * rand() / (RAND_MAX + 1.0));

            RoyaltyMsg roy;
            roy.book_id      = book.book_id;
            roy.publisher_id = publisher_id;
            roy.amount       = random_royalty();

            MPI_Send(&roy, sizeof(RoyaltyMsg), MPI_BYTE,
                     0, 1, MPI_COMM_WORLD);

            /* Издательство 2 получает 1 книгу, издательство 1 — 2 книги.
             * Чтобы не ждать лишнего, завершаемся по количеству книг,
             * адресованных именно нам. */
            int my_books = 0;
            for (int i = 0; i < BOOKS; ++i)
                if (dest[i] == publisher_id) ++my_books;

            static int served = 0;
            if (++served >= my_books) break;
        }
    }

    MPI_Finalize();
    return 0;
}
