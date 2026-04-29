#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#define TOTAL_ITERATIONS 100000000LL
#define STUDENT_NUMBER 20
#define BLOCK_SIZE (10 * STUDENT_NUMBER)

typedef struct {
    int index;
    HANDLE threadHandle;
    HANDLE startEvent;   // main tells worker: start current block
    HANDLE doneEvent;    // worker tells main: block finished
    volatile LONG shouldExit;
    long long start;
    long long end;
} WorkerData;

static CRITICAL_SECTION g_sumLock;
static double g_sum = 0.0;

DWORD WINAPI workerProc(LPVOID param) {
    WorkerData* w = (WorkerData*)param;

    while (1) {
        WaitForSingleObject(w->startEvent, INFINITE);

        if (w->shouldExit) {
            break;
        }

        double localSum = 0.0;
        for (long long k = w->start; k < w->end; ++k) {
            double term = ((k % 2) == 0 ? 1.0 : -1.0) / (2.0 * (double)k + 1.0);
            localSum += term;
        }

        EnterCriticalSection(&g_sumLock);
        g_sum += localSum;
        LeaveCriticalSection(&g_sumLock);

        SetEvent(w->doneEvent);
    }

    return 0;
}

double runExperiment(int threadCount) {
    WorkerData* workers = (WorkerData*)calloc(threadCount, sizeof(WorkerData));
    if (!workers) {
        fprintf(stderr, "Memory allocation failed for workers.\n");
        exit(1);
    }

    HANDLE* doneEvents = (HANDLE*)calloc(threadCount, sizeof(HANDLE));
    if (!doneEvents) {
        fprintf(stderr, "Memory allocation failed for doneEvents.\n");
        free(workers);
        exit(1);
    }

    g_sum = 0.0;
    InitializeCriticalSection(&g_sumLock);

    for (int i = 0; i < threadCount; ++i) {
        workers[i].index = i;
        workers[i].shouldExit = 0;
        workers[i].start = 0;
        workers[i].end = 0;

        workers[i].startEvent = CreateEvent(NULL, FALSE, FALSE, NULL); // auto-reset
        workers[i].doneEvent  = CreateEvent(NULL, FALSE, FALSE, NULL); // auto-reset

        if (workers[i].startEvent == NULL || workers[i].doneEvent == NULL) {
            fprintf(stderr, "CreateEvent failed for worker %d.\n", i);
            exit(1);
        }

        workers[i].threadHandle = CreateThread(
            NULL,
            0,
            workerProc,
            &workers[i],
            CREATE_SUSPENDED,
            NULL
        );

        if (workers[i].threadHandle == NULL) {
            fprintf(stderr, "CreateThread failed for worker %d.\n", i);
            exit(1);
        }

        doneEvents[i] = workers[i].doneEvent;
    }

    LARGE_INTEGER freq, t1, t2;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t1);

    long long nextStart = 0;
    int workerActive[16] = {0};   // enough because max is 16 in lab
    int activeCount = 0;

    // initial assignment
    for (int i = 0; i < threadCount; ++i) {
        if (nextStart < TOTAL_ITERATIONS) {
            workers[i].start = nextStart;
            workers[i].end = nextStart + BLOCK_SIZE;
            if (workers[i].end > TOTAL_ITERATIONS) {
                workers[i].end = TOTAL_ITERATIONS;
            }
            nextStart = workers[i].end;

            workerActive[i] = 1;
            activeCount++;

            ResumeThread(workers[i].threadHandle);
            SetEvent(workers[i].startEvent);
        }
    }

    while (activeCount > 0) {
        DWORD result = WaitForMultipleObjects(threadCount, doneEvents, FALSE, INFINITE);

        if (result < WAIT_OBJECT_0 || result >= WAIT_OBJECT_0 + (DWORD)threadCount) {
            fprintf(stderr, "WaitForMultipleObjects failed.\n");
            exit(1);
        }

        int i = (int)(result - WAIT_OBJECT_0);

        if (!workerActive[i]) {
            // defensive check; should not normally happen
            continue;
        }

        SuspendThread(workers[i].threadHandle);

        if (nextStart < TOTAL_ITERATIONS) {
            workers[i].start = nextStart;
            workers[i].end = nextStart + BLOCK_SIZE;
            if (workers[i].end > TOTAL_ITERATIONS) {
                workers[i].end = TOTAL_ITERATIONS;
            }
            nextStart = workers[i].end;

            ResumeThread(workers[i].threadHandle);
            SetEvent(workers[i].startEvent);
        } else {
            workerActive[i] = 0;
            activeCount--;
        }
    }

    QueryPerformanceCounter(&t2);

    // tell all threads to exit
    for (int i = 0; i < threadCount; ++i) {
        workers[i].shouldExit = 1;
        ResumeThread(workers[i].threadHandle);
        SetEvent(workers[i].startEvent);
    }

    HANDLE* threadHandles = (HANDLE*)calloc(threadCount, sizeof(HANDLE));
    if (!threadHandles) {
        fprintf(stderr, "Memory allocation failed for threadHandles.\n");
        exit(1);
    }

    for (int i = 0; i < threadCount; ++i) {
        threadHandles[i] = workers[i].threadHandle;
    }

    WaitForMultipleObjects(threadCount, threadHandles, TRUE, INFINITE);

    double pi = 4.0 * g_sum;
    double elapsed = (double)(t2.QuadPart - t1.QuadPart) / (double)freq.QuadPart;

    printf("Threads = %d | PI = %.15f | Time = %.6f sec\n", threadCount, pi, elapsed);

    for (int i = 0; i < threadCount; ++i) {
        CloseHandle(workers[i].threadHandle);
        CloseHandle(workers[i].startEvent);
        CloseHandle(workers[i].doneEvent);
    }

    DeleteCriticalSection(&g_sumLock);
    free(threadHandles);
    free(doneEvents);
    free(workers);

    return elapsed;
}

int main(void) {
    int threadCounts[] = {1, 2, 4, 8, 12, 16};
    int count = sizeof(threadCounts) / sizeof(threadCounts[0]);

    printf("Win32 API version\n");
    printf("TOTAL_ITERATIONS = %lld\n", TOTAL_ITERATIONS);
    printf("STUDENT_NUMBER   = %d\n", STUDENT_NUMBER);
    printf("BLOCK_SIZE       = %d\n\n", BLOCK_SIZE);

    FILE* f = fopen("win32_results.csv", "w");
    if (!f) {
        fprintf(stderr, "Cannot open win32_results.csv for writing.\n");
        return 1;
    }

    fprintf(f, "threads,time_sec\n");

    for (int i = 0; i < count; ++i) {
        double t = runExperiment(threadCounts[i]);
        fprintf(f, "%d,%.6f\n", threadCounts[i], t);
    }

    fclose(f);

    printf("\nResults saved to win32_results.csv\n");
    printf("Press Enter to exit...");
    getchar();
    getchar();

    return 0;
}
