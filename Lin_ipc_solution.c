// linux_ipc_solution_mq.c
// Build: gcc -O2 -Wall -Wextra -o linux_ipc_solution_mq linux_ipc_solution_mq.c -lrt
// Run (2 terminals):
//   Terminal 1: ./linux_ipc_solution_mq server
//   Terminal 2: ./linux_ipc_solution_mq client

#define _POSIX_C_SOURCE 200809L
#include <mqueue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>

#define MQ_NAME "/evertrust_txn_mq"
#define MAXMSG  10

typedef struct {
    char     txn_id[32];
    char     account_id[32];
    uint32_t seq;
    int32_t  amount_cents;
} Transaction;

static void die(const char *m) { perror(m); exit(1); }

static int run_server(void) {
    struct mq_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.mq_maxmsg = MAXMSG;
    attr.mq_msgsize = sizeof(Transaction);

    mq_unlink(MQ_NAME); // clean old

    mqd_t mq = mq_open(MQ_NAME, O_CREAT | O_RDONLY, 0600, &attr);
    if (mq == (mqd_t)-1) die("mq_open(server)");

    printf("[LINUX P2 VALIDATION] MQ server running: %s\n", MQ_NAME);

    while (1) {
        Transaction t;
        ssize_t n = mq_receive(mq, (char*)&t, sizeof(t), NULL);
        if (n < 0) die("mq_receive");

        if (strcmp(t.txn_id, "STOP") == 0) {
            printf("[LINUX P2 VALIDATION] STOP received.\n");
            break;
        }

        // Validation stage (demo)
        printf("VALIDATE: txn=%s acc=%s seq=%u amount=%d\n",
               t.txn_id, t.account_id, t.seq, t.amount_cents);
    }

    mq_close(mq);
    mq_unlink(MQ_NAME);
    return 0;
}

static int run_client(void) {
    mqd_t mq = mq_open(MQ_NAME, O_WRONLY);
    if (mq == (mqd_t)-1) {
        fprintf(stderr, "Start server first. mq_open(client) failed: %s\n", strerror(errno));
        return 1;
    }

    printf("[LINUX P1 INTAKE] Sending transactions as atomic MQ messages...\n");

    for (uint32_t i = 1; i <= 100; i++) {
        Transaction t;
        memset(&t, 0, sizeof(t));
        snprintf(t.txn_id, sizeof(t.txn_id), "txn-%u-pid-%d", i, getpid());
        snprintf(t.account_id, sizeof(t.account_id), "ACC-001");
        t.seq = i;
        t.amount_cents = 1000 * (int)i;

        if (mq_send(mq, (const char*)&t, sizeof(t), 0) < 0) die("mq_send");
    }

    // Stop signal
    Transaction stop;
    memset(&stop, 0, sizeof(stop));
    strcpy(stop.txn_id, "STOP");
    mq_send(mq, (const char*)&stop, sizeof(stop), 0);

    mq_close(mq);
    printf("[LINUX P1 INTAKE] Done.\n");
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s server|client\n", argv[0]);
        return 1;
    }
    if (strcmp(argv[1], "server") == 0) return run_server();
    if (strcmp(argv[1], "client") == 0) return run_client();

    fprintf(stderr, "Invalid role. Use server or client.\n");
    return 1;
}
