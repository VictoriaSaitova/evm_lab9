#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "windows.h"

#define OFFSET (16 * 1024 * 1024)  // смещение между началами фрагментов
#define MAXN   32                  // максимальное число фрагментов
#define ACCESS 50000000            // обращений на одну точку графика

static volatile int sink;          // чтобы компилятор не выбросил цикл обхода

static inline uint64_t rdtsc(void)
{
    unsigned lo, hi;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

int main(int argc, char **argv)
{
    SetConsoleOutputCP(CP_UTF8);
    size_t size = (argc > 1 ? (size_t)atoi(argv[1]) : 32) * 1024;  // байт
    if (size < 1024 || size > (size_t)OFFSET) {
        fprintf(stderr, "Размер кэша: от 1 КБ до %d КБ\n", OFFSET / 1024);
        return 1;
    }

    size_t step  = (size_t)OFFSET / sizeof(int);
    size_t total = step * (MAXN - 1) + size / sizeof(int);
    int *a = (int *)malloc(total * sizeof(int));
    if (!a) {
        perror("malloc");
        return 1;
    }

    printf("Размер фрагментов (суммарно): %zu КБ\n", size / 1024);
    printf("Смещение между фрагментами:   %d МБ\n", OFFSET / (1024 * 1024));
    printf("N\tтакты/элемент\n");

    for (int n = 1; n <= MAXN; n++) {
        size_t frag = (size / sizeof(int)) / n;   // элементов в одном фрагменте
        size_t cnt  = frag * n;
        int repeat  = (int)(ACCESS / cnt);
        if (repeat < 3) repeat = 3;

        // связанный список: сначала нулевые элементы всех фрагментов, затем первые элементы всех фрагментов и т.д.
        for (size_t i = 0; i < frag; i++)
            for (int j = 0; j < n; j++) {
                size_t cur  = i + (size_t)j * step;
                size_t next = (j + 1 < n) ? (i + (size_t)(j + 1) * step)
                                          : ((i + 1 < frag) ? (i + 1) : 0);
                a[cur] = (int)next;
            }

        int idx = 0;
        for (size_t k = 0; k < cnt; k++) idx = a[idx];   // прогрев

        uint64_t t0 = rdtsc();
        for (int r = 0; r < repeat; r++)
            for (size_t k = 0; k < cnt; k++) idx = a[idx];
        uint64_t t1 = rdtsc();
        sink = idx;

        printf("%d\t%.2f\n", n, (double)(t1 - t0) / ((double)cnt * repeat));
        fflush(stdout);
    }

    free(a);
    return 0;
}