#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define PIPE_NAME "\\\\.\\pipe\\evertrust_txn_pipe"

#pragma pack(push, 1)
typedef struct {
    char     txn_id[32];
    char     account_id[32];
    uint32_t seq;
    int32_t  amount_cents;
} Transaction;
#pragma pack(pop)

static int run_server(void) {
    HANDLE pipe = CreateNamedPipeA(
        PIPE_NAME,
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,  // ✅ message boundaries
        1,
        4096, 4096,
        0,
        NULL
    );

    if (pipe == INVALID_HANDLE_VALUE) {
        printf("CreateNamedPipe failed: %lu\n", GetLastError());
        return 1;
    }

    printf("[WIN P2 VALIDATION] Waiting for client on %s\n", PIPE_NAME);

    if (!ConnectNamedPipe(pipe, NULL) && GetLastError() != ERROR_PIPE_CONNECTED) {
        printf("ConnectNamedPipe failed: %lu\n", GetLastError());
        CloseHandle(pipe);
        return 1;
    }

    while (1) {
        Transaction t;
        DWORD got = 0;

        BOOL ok = ReadFile(pipe, &t, sizeof(t), &got, NULL);
        if (!ok || got != sizeof(t)) {
            printf("[WIN P2 VALIDATION] Disconnect/partial read.\n");
            break;
        }

        if (strcmp(t.txn_id, "STOP") == 0) {
            printf("[WIN P2 VALIDATION] STOP received.\n");
            break;
        }

        printf("VALIDATE: txn=%s acc=%s seq=%u amount=%d\n",
               t.txn_id, t.account_id, t.seq, t.amount_cents);
    }

    FlushFileBuffers(pipe);
    DisconnectNamedPipe(pipe);
    CloseHandle(pipe);
    return 0;
}

static int run_client(void) {
    if (!WaitNamedPipeA(PIPE_NAME, 5000)) {
        printf("Pipe not available: %lu\n", GetLastError());
        return 1;
    }

    HANDLE h = CreateFileA(
        PIPE_NAME,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL,
        OPEN_EXISTING,
        0, NULL
    );

    if (h == INVALID_HANDLE_VALUE) {
        printf("CreateFile failed: %lu\n", GetLastError());
        return 1;
    }

    DWORD mode = PIPE_READMODE_MESSAGE;
    SetNamedPipeHandleState(h, &mode, NULL, NULL);

    printf("[WIN P1 INTAKE] Sending transactions (message-safe)...\n");

    for (uint32_t i = 1; i <= 100; i++) {
        Transaction t;
        memset(&t, 0, sizeof(t));
        sprintf(t.txn_id, "txn-%u", i);
        sprintf(t.account_id, "ACC-001");
        t.seq = i;
        t.amount_cents = 1000 + (int)i;

        DWORD put = 0;
        if (!WriteFile(h, &t, sizeof(t), &put, NULL) || put != sizeof(t)) {
            printf("WriteFile failed: %lu\n", GetLastError());
            break;
        }
    }

    Transaction stop;
    memset(&stop, 0, sizeof(stop));
    strcpy(stop.txn_id, "STOP");
    DWORD put = 0;
    WriteFile(h, &stop, sizeof(stop), &put, NULL);

    CloseHandle(h);
    printf("[WIN P1 INTAKE] Done.\n");
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("Usage: %s server|client\n", argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "server") == 0) return run_server();
    if (strcmp(argv[1], "client") == 0) return run_client();

    printf("Invalid role. Use server or client.\n");
    return 1;
}
