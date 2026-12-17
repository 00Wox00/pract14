#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <Windows.h>
using namespace std;

//#define USE_CS
#define MAX_LOGS 1000
#define MAX_TEXT 128

#ifdef USE_CS
#define LOCK EnterCriticalSection(&cs)
#define UNLOCK LeaveCriticalSection(&cs)
#else
#define LOCK
#define UNLOCK
#endif

struct LogRecord {
    DWORD threadId;
    int priority;
    DWORD tick;
    char message[MAX_TEXT];
};

struct LogBuffer {
    LogRecord records[MAX_LOGS];
    LONG index;
};

LogBuffer logBuf;
CRITICAL_SECTION cs;

DWORD WINAPI Logger(LPVOID param)
{
    srand(GetCurrentThreadId());
    while (logBuf.index < MAX_LOGS)
    {
        LOCK;
        if (logBuf.index < MAX_LOGS)
        {
            logBuf.records[logBuf.index].threadId = GetCurrentThreadId();
            logBuf.records[logBuf.index].priority = GetThreadPriority(GetCurrentThread());
            logBuf.records[logBuf.index].tick = GetTickCount();
            strcpy(logBuf.records[logBuf.index].message, (char*)param);
            logBuf.index++;
        }
        UNLOCK;
        Sleep(10 + rand() % 91);
    }
    return 0;
}

DWORD WINAPI Observer(LPVOID param)
{
    while (logBuf.index < MAX_LOGS)
    {
        LOCK;
        for (int i = logBuf.index - 5; i < logBuf.index; i++)
        {
            if (i >= 0)
            {
                cout << logBuf.records[i].threadId << " " << logBuf.records[i].priority << " " << logBuf.records[i].tick << " " << logBuf.records[i].message << endl;
            }
        }
        cout << "-----" << endl;
        UNLOCK;
        Sleep(100);
    }
    return 0;
}

int main()
{
    setlocale(0, "rus");
    SetProcessAffinityMask(GetCurrentProcess(), 1);

#ifdef USE_CS
    InitializeCriticalSection(&cs);
#endif

    logBuf.index = 0;

    HANDLE h[4];
    DWORD id[4];

    h[0] = CreateThread(NULL, 0, Logger, (void*)"Logger HIGHEST", 0, &id[0]);
    SetThreadPriority(h[0], THREAD_PRIORITY_HIGHEST);
    h[1] = CreateThread(NULL, 0, Logger, (void*)"Logger NORMAL", 0, &id[1]);
    SetThreadPriority(h[1], THREAD_PRIORITY_NORMAL);
    h[2] = CreateThread(NULL, 0, Logger, (void*)"Logger BELOW_NORMAL", 0, &id[2]);
    SetThreadPriority(h[2], THREAD_PRIORITY_BELOW_NORMAL);
    h[3] = CreateThread(NULL, 0, Observer, NULL, 0, &id[3]);
    SetThreadPriority(h[3], THREAD_PRIORITY_LOWEST);

    for (int i = 0; i < 4; i++)
    {
        if (h[i] == NULL)
        {
            cout << "Ошибка создания потока: " << GetLastError() << endl;
            return 1;
        }
    }

    WaitForMultipleObjects(4, h, TRUE, INFINITE);

    for (int i = 0; i < 4; i++)
    {
        CloseHandle(h[i]);
    }

#ifdef USE_CS
    DeleteCriticalSection(&cs);
#endif

    int count1 = 0;
    int count2 = 0;
    int count3 = 0;
    for (int i = 0; i < logBuf.index; i++)
    {
        if (logBuf.records[i].threadId == id[0])
        {
            count1++;
        }
        else if (logBuf.records[i].threadId == id[1])
        {
            count2++;
        }
        else if (logBuf.records[i].threadId == id[2])
        {
            count3++;
        }
    }

    cout << "T1 (HIGHEST): " << count1 << endl;
    cout << "T2 (NORMAL): " << count2 << endl;
    cout << "T3 (BELOW_NORMAL): " << count3 << endl;
    cout << "Всего записей: " << count1 + count2 + count3 << endl;
    cout << "Значение index: " << logBuf.index << endl;
    return 0;
} 