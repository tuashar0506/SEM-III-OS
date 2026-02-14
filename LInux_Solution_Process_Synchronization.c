// linux_solution_better.c
// Fixes lost update with a mutex around the critical section.
// Compile: gcc -O2 -pthread linux_solution_better.c -o linux_solution_better
// Run:     ./linux_solution_better

#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

#define START_BALANCE 100000
#define NUM_DEBITS    2
#define LOOPS         50000
#define DEBIT_AMOUNT  1

static long balance;
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    long amount;
    long successes;
} DebitTask;

void* debit_solution(void* arg) {
    DebitTask* t = (DebitTask*)arg;

    for (int i = 0; i < LOOPS; i++) {
        if ((i & 7) == 0) usleep(1);

        pthread_mutex_lock(&mtx);

        if (balance >= t->amount) {
            balance -= t->amount;
            t->successes++;
        }

        pthread_mutex_unlock(&mtx);
    }
    return NULL;
}

int main(void) {
    pthread_t th[NUM_DEBITS];
    DebitTask tasks[NUM_DEBITS];

    balance = START_BALANCE;

    for (int i = 0; i < NUM_DEBITS; i++) {
        tasks[i].amount = DEBIT_AMOUNT;
        tasks[i].successes = 0;
        pthread_create(&th[i], NULL, debit_solution, &tasks[i]);
    }

    for (int i = 0; i < NUM_DEBITS; i++) pthread_join(th[i], NULL);

    long total_success = 0;
    for (int i = 0; i < NUM_DEBITS; i++) total_success += tasks[i].successes;

    long expected = START_BALANCE - total_success;

    printf("=== LINUX SOLUTION (SAFE) ===\n");
    printf("Total successful debits: %ld\n", total_success);
    printf("Expected final balance:  %ld\n", expected);
    printf("Actual final balance:    %ld\n", balance);

    if (balance == expected) {
        printf("✅ Correct: mutex prevents lost updates.\n");
    } else {
        printf("❌ Unexpected mismatch (should not happen).\n");
    }

    return 0;
}
