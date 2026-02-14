#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <limits.h>
#include <windows.h>

#define MAX_PROCESSES 10
#define MAX_NAME_LENGTH 50

typedef struct {
    char name[MAX_NAME_LENGTH];
    int arrival;
    int burst;
    int priority;
    int remaining;
    int completion;
    int turnaround;
    int waiting;
    int response;
    bool started;
} Process;

typedef struct Node {
    Process* process;
    struct Node* next;
} Node;

typedef struct {
    Node* front;
    Node* rear;
} Queue;

// Console color functions
void setColor(int color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);
}

void resetColor() {
    setColor(7); // White
}

// Queue operations
Queue* createQueue() {
    Queue* q = (Queue*)malloc(sizeof(Queue));
    q->front = q->rear = NULL;
    return q;
}

void enqueue(Queue* q, Process* p) {
    Node* newNode = (Node*)malloc(sizeof(Node));
    newNode->process = p;
    newNode->next = NULL;
    
    if (q->rear == NULL) {
        q->front = q->rear = newNode;
        return;
    }
    
    q->rear->next = newNode;
    q->rear = newNode;
}

Process* dequeue(Queue* q) {
    if (q->front == NULL)
        return NULL;
    
    Node* temp = q->front;
    Process* p = temp->process;
    q->front = q->front->next;
    
    if (q->front == NULL)
        q->rear = NULL;
    
    free(temp);
    return p;
}

bool isQueueEmpty(Queue* q) {
    return q->front == NULL;
}

void freeQueue(Queue* q) {
    while (!isQueueEmpty(q)) {
        dequeue(q);
    }
    free(q);
}

// Utility functions
void resetProcesses(Process processes[], int n) {
    for (int i = 0; i < n; i++) {
        processes[i].remaining = processes[i].burst;
        processes[i].completion = 0;
        processes[i].turnaround = 0;
        processes[i].waiting = 0;
        processes[i].response = -1;
        processes[i].started = false;
    }
}

void calculateMetrics(Process processes[], int n) {
    for (int i = 0; i < n; i++) {
        processes[i].turnaround = processes[i].completion - processes[i].arrival;
        processes[i].waiting = processes[i].turnaround - processes[i].burst;
    }
}

int min_int(int a, int b) {
    return (a < b) ? a : b;
}

int max_int(int a, int b) {
    return (a > b) ? a : b;
}

void displayResults(Process processes[], int n, const char* algorithm) {
    setColor(11); // Cyan
    printf("\n========================================\n");
    printf("   %s Scheduling Results\n", algorithm);
    printf("========================================\n\n");
    resetColor();
    
    setColor(14); // Yellow
    printf("%-25s %-10s %-10s %-12s %-12s %-10s %-10s\n",
           "Process", "Arrival", "Burst", "Completion", "Turnaround", "Waiting", "Response");
    resetColor();
    printf("--------------------------------------------------------------------------------\n");
    
    for (int i = 0; i < n; i++) {
        printf("%-25s %-10d %-10d %-12d %-12d %-10d %-10d\n",
               processes[i].name,
               processes[i].arrival,
               processes[i].burst,
               processes[i].completion,
               processes[i].turnaround,
               processes[i].waiting,
               processes[i].response);
    }
    
    // Calculate performance metrics
    double avgTurnaround = 0, avgWaiting = 0, avgResponse = 0;
    int totalBurst = 0;
    int maxCompletion = 0;
    
    for (int i = 0; i < n; i++) {
        avgTurnaround += processes[i].turnaround;
        avgWaiting += processes[i].waiting;
        avgResponse += processes[i].response;
        totalBurst += processes[i].burst;
        maxCompletion = max_int(maxCompletion, processes[i].completion);
    }
    
    avgTurnaround /= n;
    avgWaiting /= n;
    avgResponse /= n;
    
    double throughput = (double)n / maxCompletion;
    double cpuUtilization = ((double)totalBurst / maxCompletion) * 100;
    
    setColor(10); // Green
    printf("\n========================================\n");
    printf("   Performance Metrics\n");
    printf("========================================\n");
    resetColor();
    printf("Average Turnaround Time: %.2f units\n", avgTurnaround);
    printf("Average Waiting Time:    %.2f units\n", avgWaiting);
    printf("Average Response Time:   %.2f units\n", avgResponse);
    printf("Throughput:              %.4f processes/unit\n", throughput);
    printf("CPU Utilization:         %.2f%%\n", cpuUtilization);
    printf("Total Time:              %d units\n", maxCompletion);
    setColor(10);
    printf("========================================\n\n");
    resetColor();
}

// Scheduling Algorithms
void fcfs(Process processes[], int n) {
    resetProcesses(processes, n);
    
    // Sort by arrival time
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (processes[j].arrival > processes[j + 1].arrival) {
                Process temp = processes[j];
                processes[j] = processes[j + 1];
                processes[j + 1] = temp;
            }
        }
    }
    
    int currentTime = 0;
    
    for (int i = 0; i < n; i++) {
        if (currentTime < processes[i].arrival) {
            currentTime = processes[i].arrival;
        }
        
        processes[i].response = currentTime - processes[i].arrival;
        processes[i].started = true;
        currentTime += processes[i].burst;
        processes[i].completion = currentTime;
    }
    
    calculateMetrics(processes, n);
    displayResults(processes, n, "FCFS (First Come First Serve)");
}

void sjf(Process processes[], int n) {
    resetProcesses(processes, n);
    
    Process completed[MAX_PROCESSES];
    bool isCompleted[MAX_PROCESSES] = {false};
    int completedCount = 0;
    int currentTime = 0;
    
    while (completedCount < n) {
        int shortestIdx = -1;
        int shortestBurst = INT_MAX;
        
        // Find process with shortest burst time among arrived processes
        for (int i = 0; i < n; i++) {
            if (!isCompleted[i] && processes[i].arrival <= currentTime) {
                if (processes[i].burst < shortestBurst) {
                    shortestBurst = processes[i].burst;
                    shortestIdx = i;
                }
            }
        }
        
        if (shortestIdx == -1) {
            currentTime++;
            continue;
        }
        
        processes[shortestIdx].response = currentTime - processes[shortestIdx].arrival;
        currentTime += processes[shortestIdx].burst;
        processes[shortestIdx].completion = currentTime;
        
        completed[completedCount] = processes[shortestIdx];
        isCompleted[shortestIdx] = true;
        completedCount++;
    }
    
    // Copy back completed processes
    for (int i = 0; i < n; i++) {
        processes[i] = completed[i];
    }
    
    calculateMetrics(processes, n);
    displayResults(processes, n, "SJF (Shortest Job First)");
}

void roundRobin(Process processes[], int n, int quantum) {
    resetProcesses(processes, n);
    
    Queue* readyQueue = createQueue();
    int currentTime = 0;
    int completed = 0;
    bool inQueue[MAX_PROCESSES] = {false};
    
    while (completed < n) {
        // Add newly arrived processes to queue
        for (int i = 0; i < n; i++) {
            if (!inQueue[i] && processes[i].arrival <= currentTime && 
                processes[i].remaining > 0) {
                enqueue(readyQueue, &processes[i]);
                inQueue[i] = true;
            }
        }
        
        if (isQueueEmpty(readyQueue)) {
            currentTime++;
            continue;
        }
        
        Process* current = dequeue(readyQueue);
        int idx = current - processes;
        
        if (!current->started) {
            current->response = currentTime - current->arrival;
            current->started = true;
        }
        
            int execTime = min_int(quantum, current->remaining);
        current->remaining -= execTime;
        currentTime += execTime;
        
        // Add processes that arrived during execution
        for (int i = 0; i < n; i++) {
            if (!inQueue[i] && processes[i].arrival <= currentTime && 
                processes[i].remaining > 0) {
                enqueue(readyQueue, &processes[i]);
                inQueue[i] = true;
            }
        }
        
        if (current->remaining > 0) {
            enqueue(readyQueue, current);
        } else {
            current->completion = currentTime;
            completed++;
            inQueue[idx] = false;
        }
    }
    
    freeQueue(readyQueue);
    calculateMetrics(processes, n);
    
    char resultTitle[100];
    sprintf(resultTitle, "Round Robin (Quantum = %d)", quantum);
    displayResults(processes, n, resultTitle);
}

void priorityScheduling(Process processes[], int n) {
    resetProcesses(processes, n);
    
    Process completed[MAX_PROCESSES];
    bool isCompleted[MAX_PROCESSES] = {false};
    int completedCount = 0;
    int currentTime = 0;
    
    while (completedCount < n) {
        int highestIdx = -1;
        int highestPriority = INT_MAX;
        
        // Find process with highest priority (lowest number) among arrived processes
        for (int i = 0; i < n; i++) {
            if (!isCompleted[i] && processes[i].arrival <= currentTime) {
                if (processes[i].priority < highestPriority || 
                    (processes[i].priority == highestPriority && 
                     processes[i].arrival < processes[highestIdx].arrival)) {
                    highestPriority = processes[i].priority;
                    highestIdx = i;
                }
            }
        }
        
        if (highestIdx == -1) {
            currentTime++;
            continue;
        }
        
        processes[highestIdx].response = currentTime - processes[highestIdx].arrival;
        currentTime += processes[highestIdx].burst;
        processes[highestIdx].completion = currentTime;
        
        completed[completedCount] = processes[highestIdx];
        isCompleted[highestIdx] = true;
        completedCount++;
    }
    
    // Copy back completed processes
    for (int i = 0; i < n; i++) {
        processes[i] = completed[i];
    }
    
    calculateMetrics(processes, n);
    displayResults(processes, n, "Priority Scheduling (1=Highest)");
}

void priorityRoundRobin(Process processes[], int n, int quantum) {
    resetProcesses(processes, n);
    
    int currentTime = 0;
    int completed = 0;
    
    while (completed < n) {
        int highestIdx = -1;
        int highestPriority = INT_MAX;
        
        // Find process with highest priority among arrived processes with remaining time
        for (int i = 0; i < n; i++) {
            if (processes[i].arrival <= currentTime && processes[i].remaining > 0) {
                if (processes[i].priority < highestPriority || 
                    (processes[i].priority == highestPriority && 
                     processes[i].arrival < processes[highestIdx].arrival)) {
                    highestPriority = processes[i].priority;
                    highestIdx = i;
                }
            }
        }
        
        if (highestIdx == -1) {
            currentTime++;
            continue;
        }
        
        if (!processes[highestIdx].started) {
            processes[highestIdx].response = currentTime - processes[highestIdx].arrival;
            processes[highestIdx].started = true;
        }
        
            int execTime = min_int(quantum, processes[highestIdx].remaining);
        processes[highestIdx].remaining -= execTime;
        currentTime += execTime;
        
        if (processes[highestIdx].remaining == 0) {
            processes[highestIdx].completion = currentTime;
            completed++;
        }
    }
    
    calculateMetrics(processes, n);
    
    char resultTitle[100];
    sprintf(resultTitle, "Priority Round Robin (Quantum = %d)", quantum);
    displayResults(processes, n, resultTitle);
}

void displayMenu() {
    setColor(13); // Magenta
    printf("\n========================================\n");
    printf("   CPU Scheduling Simulator (Windows)\n");
    printf("========================================\n");
    resetColor();
    printf("1. FCFS (First Come First Serve)\n");
    printf("2. SJF (Shortest Job First)\n");
    printf("3. Round Robin\n");
    printf("4. Priority Scheduling\n");
    printf("5. Priority Round Robin\n");
    printf("6. Run All Algorithms\n");
    printf("7. Exit\n");
    setColor(13);
    printf("========================================\n");
    resetColor();
    printf("Enter your choice: ");
}

void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int main() {
    // Set console title
    SetConsoleTitle(TEXT("CPU Scheduling Simulator - Windows"));
    
    // Initialize process data
    Process processes[4] = {
        {"P1 (Transaction Intake)", 0, 21, 1, 21, 0, 0, 0, -1, false},
        {"P2 (Validation)", 0, 52, 2, 52, 0, 0, 0, -1, false},
        {"P3 (DB Commit)", 18, 4, 4, 4, 0, 0, 0, -1, false},
        {"P4 (Monitoring)", 0, 33, 3, 33, 0, 0, 0, -1, false}
    };
    
    int n = 4;
    
    setColor(11); // Cyan
    printf("\n========================================\n");
    printf("   Process Information\n");
    printf("========================================\n");
    setColor(14); // Yellow
    printf("%-25s %-10s %-10s %-10s\n", "Process", "Arrival", "Burst", "Priority");
    resetColor();
    printf("-------------------------------------------------------\n");
    for (int i = 0; i < n; i++) {
        printf("%-25s %-10d %-10d %-10d\n",
               processes[i].name,
               processes[i].arrival,
               processes[i].burst,
               processes[i].priority);
    }
    
    Process backup[4];
    
    while (1) {
        // Create backup of original processes
        for (int i = 0; i < n; i++) {
            backup[i] = processes[i];
        }
        
        displayMenu();
        int choice;
        
        if (scanf("%d", &choice) != 1) {
            clearInputBuffer();
            setColor(12); // Red
            printf("\nInvalid input! Please enter a number.\n");
            resetColor();
            continue;
        }
        clearInputBuffer();
        
        // Restore backup before each algorithm
        for (int i = 0; i < n; i++) {
            processes[i] = backup[i];
        }
        
        switch (choice) {
            case 1:
                fcfs(processes, n);
                break;
            case 2:
                sjf(processes, n);
                break;
            case 3: {
                int quantum;
                printf("Enter time quantum: ");
                if (scanf("%d", &quantum) != 1 || quantum <= 0) {
                    clearInputBuffer();
                    setColor(12); // Red
                    printf("\nInvalid quantum! Please enter a positive number.\n");
                    resetColor();
                    continue;
                }
                clearInputBuffer();
                roundRobin(processes, n, quantum);
                break;
            }
            case 4:
                priorityScheduling(processes, n);
                break;
            case 5: {
                int quantum;
                printf("Enter time quantum: ");
                if (scanf("%d", &quantum) != 1 || quantum <= 0) {
                    clearInputBuffer();
                    setColor(12); // Red
                    printf("\nInvalid quantum! Please enter a positive number.\n");
                    resetColor();
                    continue;
                }
                clearInputBuffer();
                priorityRoundRobin(processes, n, quantum);
                break;
            }
            case 6:
                for (int i = 0; i < n; i++) processes[i] = backup[i];
                fcfs(processes, n);
                
                for (int i = 0; i < n; i++) processes[i] = backup[i];
                sjf(processes, n);
                
                for (int i = 0; i < n; i++) processes[i] = backup[i];
                roundRobin(processes, n, 5);
                
                for (int i = 0; i < n; i++) processes[i] = backup[i];
                priorityScheduling(processes, n);
                
                for (int i = 0; i < n; i++) processes[i] = backup[i];
                priorityRoundRobin(processes, n, 5);
                break;
            case 7:
                setColor(10); // Green
                printf("\nExiting... Thank you!\n");
                resetColor();
                return 0;
            default:
                setColor(12); // Red
                printf("\nInvalid choice! Please try again.\n");
                resetColor();
        }
    }
    
    return 0;
}