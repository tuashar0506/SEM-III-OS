#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

#define START_BALANCE 100000
#define NUM_DEBITS    2
#define LOOPS         50000
#define DEBIT_AMOUNT  1

static LONG balance;
static CRITICAL_SECTION cs;

typedef struct {
    LONG amount;
    LONG successes;
} DebitTask;

DWORD WINAPI debit_solution(LPVOID param) {
    DebitTask* t = (DebitTask*)param;

    for (int i = 0; i < LOOPS; i++) {
        if ((i & 7) == 0) Sleep(0);

        EnterCriticalSection(&cs);

        if (balance >= t->amount) {
            balance -= t->amount;
            t->successes++;
        }

        LeaveCriticalSection(&cs);
    }
    return 0;
}

int main(void) {
    HANDLE th[NUM_DEBITS];
    DWORD ids[NUM_DEBITS];
    DebitTask tasks[NUM_DEBITS];

    balance = START_BALANCE;
    InitializeCriticalSection(&cs);

    for (int i = 0; i < NUM_DEBITS; i++) {
        tasks[i].amount = DEBIT_AMOUNT;
        tasks[i].successes = 0;
        th[i] = CreateThread(NULL, 0, debit_solution, &tasks[i], 0, &ids[i]);
    }

    WaitForMultipleObjects(NUM_DEBITS, th, TRUE, INFINITE);
    for (int i = 0; i < NUM_DEBITS; i++) CloseHandle(th[i]);

    DeleteCriticalSection(&cs);

    LONG total_success = 0;
    for (int i = 0; i < NUM_DEBITS; i++) total_success += tasks[i].successes;

    LONG expected = START_BALANCE - total_success;

    printf("=== WINDOWS SOLUTION (SAFE) ===\n");
    printf("Total successful debits: %ld\n", total_success);
    printf("Expected final balance:  %ld\n", expected);
    printf("Actual final balance:    %ld\n", balance);

    if (balance == expected) {
        printf(" Correct: critical section prevents lost updates.\n");
    } else {
        printf(" Unexpected mismatch (should not happen).\n");
    }

    return 0;
}
