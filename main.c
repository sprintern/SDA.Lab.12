#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct {
    long long comparisons;
    long long moves;
    double seconds;
    int result_index;
} Metrics;

static long long g_standard_comparisons = 0;

static int compare_ints(const void *a, const void *b) {
    int x = *(const int *)a;
    int y = *(const int *)b;
    return (x > y) - (x < y);
}

static int compare_ints_counted(const void *a, const void *b) {
    g_standard_comparisons++;
    return compare_ints(a, b);
}

static int binary_search_recursive(const int *a, int left, int right, int key,
                                   int ascending, Metrics *metrics) {
    int mid;

    if (left > right) {
        return -1;
    }

    mid = left + (right - left) / 2;
    metrics->comparisons++;

    if (a[mid] == key) {
        return mid;
    }

    metrics->comparisons++;
    if (ascending) {
        if (key < a[mid]) {
            return binary_search_recursive(a, left, mid - 1, key, ascending, metrics);
        }
        return binary_search_recursive(a, mid + 1, right, key, ascending, metrics);
    }

    if (key > a[mid]) {
        return binary_search_recursive(a, left, mid - 1, key, ascending, metrics);
    }
    return binary_search_recursive(a, mid + 1, right, key, ascending, metrics);
}

static Metrics run_custom_search(const int *a, int n, int key, int ascending) {
    Metrics metrics = {0, 0, 0.0, -1};
    clock_t start = clock();
    metrics.result_index = binary_search_recursive(a, 0, n - 1, key, ascending, &metrics);
    metrics.seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    return metrics;
}

static Metrics run_bsearch(const int *a, int n, int key) {
    Metrics metrics = {0, 0, 0.0, -1};
    g_standard_comparisons = 0;
    clock_t start = clock();
    int *found = (int *)bsearch(&key, a, (size_t)n, sizeof(int), compare_ints_counted);
    metrics.seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    metrics.comparisons = g_standard_comparisons;
    metrics.result_index = found ? (int)(found - a) : -1;
    return metrics;
}

static int *allocate_array(int n) {
    int *a = (int *)malloc((size_t)n * sizeof(int));
    if (!a) {
        printf("Eroare la alocarea memoriei pentru n=%d.\n", n);
    }
    return a;
}

static void fill_random(int *a, int n) {
    for (int i = 0; i < n; i++) {
        a[i] = rand() % (n * 3 + 1);
    }
}

static void fill_ascending(int *a, int n) {
    for (int i = 0; i < n; i++) {
        a[i] = i * 2;
    }
}

static void fill_descending(int *a, int n) {
    for (int i = 0; i < n; i++) {
        a[i] = (n - i - 1) * 2;
    }
}

static void print_array(const int *a, int n) {
    for (int i = 0; i < n; i++) {
        printf("%d ", a[i]);
    }
    printf("\n");
}

static void print_metrics(const char *label, int n, int key, Metrics metrics) {
    printf("%-24s n=%d key=%d index=%d time=%.8f sec comparisons=%lld moves=%lld\n",
           label, n, key, metrics.result_index, metrics.seconds,
           metrics.comparisons, metrics.moves);
}

static void analyze_array(const char *label, int *a, int n, int key, int ascending) {
    Metrics custom = run_custom_search(a, n, key, ascending);
    print_metrics(label, n, key, custom);
}

static void run_sizes(void (*fill)(int *, int), const char *label, int ascending) {
    int sizes[] = {10000, 100000, 1000000};

    for (int i = 0; i < 3; i++) {
        int n = sizes[i];
        int *a = allocate_array(n);
        int key;

        if (!a) return;
        fill(a, n);

        if (fill == fill_random) {
            qsort(a, (size_t)n, sizeof(int), compare_ints);
            ascending = 1;
        }

        key = a[n - 1];
        analyze_array(label, a, n, key, ascending);
        free(a);
    }
}

static void demo_array(void) {
    int n;
    int *a;
    int key;
    Metrics metrics;

    printf("n (5..20): ");
    if (scanf("%d", &n) != 1 || n < 5 || n > 20) {
        printf("n invalid.\n");
        return;
    }

    a = allocate_array(n);
    if (!a) return;

    printf("Introdu %d elemente sortate crescator:\n", n);
    for (int i = 0; i < n; i++) {
        printf("a[%d] = ", i);
        if (scanf("%d", &a[i]) != 1) {
            printf("Input invalid.\n");
            free(a);
            return;
        }
    }

    printf("Cheia cautata: ");
    if (scanf("%d", &key) != 1) {
        printf("Input invalid.\n");
        free(a);
        return;
    }

    printf("Tabloul: ");
    print_array(a, n);
    metrics = run_custom_search(a, n, key, 1);
    print_metrics("Cautare binara rec.", n, key, metrics);
    free(a);
}

static void compare_with_standard(void) {
    int sizes[] = {10000, 100000, 1000000};

    for (int i = 0; i < 3; i++) {
        int n = sizes[i];
        int *a = allocate_array(n);
        int key;
        Metrics custom;
        Metrics standard;

        if (!a) return;
        fill_ascending(a, n);
        key = a[n - 1];

        custom = run_custom_search(a, n, key, 1);
        standard = run_bsearch(a, n, key);

        print_metrics("Functia proprie", n, key, custom);
        print_metrics("bsearch()", n, key, standard);
        printf("\n");
        free(a);
    }
}

static void print_menu(void) {
    printf("\n=========== MENIU LAB 12 ===========\n");
    printf("1. Tabloul demonstrativ de n elemente (5 <= n <= 20)\n");
    printf("2. Tabloul cu valori aleatorii (n=10000, 100000, 1000000)\n");
    printf("3. Tabloul sortat crescator (n=10000, 100000, 1000000)\n");
    printf("4. Tabloul sortat descrescator (n=10000, 100000, 1000000)\n");
    printf("5. Analiza empirica a functiei bsearch() din biblioteca standard\n");
    printf("0. Iesire din program\n");
    printf("====================================\n");
}

int main(void) {
    int opt;
    srand((unsigned)time(NULL));

    do {
        print_menu();
        printf("Optiunea: ");
        if (scanf("%d", &opt) != 1) {
            int c;
            printf("Input invalid.\n");
            while ((c = getchar()) != '\n' && c != EOF) {}
            continue;
        }

        switch (opt) {
            case 1:
                demo_array();
                break;
            case 2:
                printf("Nota: valorile aleatorii sunt sortate crescator inainte de cautarea binara.\n");
                run_sizes(fill_random, "Aleatoriu sortat", 1);
                break;
            case 3:
                run_sizes(fill_ascending, "Sortat crescator", 1);
                break;
            case 4:
                run_sizes(fill_descending, "Sortat descrescator", 0);
                break;
            case 5:
                compare_with_standard();
                break;
            case 0:
                break;
            default:
                printf("Optiune inexistenta.\n");
        }
    } while (opt != 0);

    return 0;
}
