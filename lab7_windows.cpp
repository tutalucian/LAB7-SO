#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <windows.h>

using namespace std;

const int NR_FIRE = 10;
const int NR_ACCESARI = 5;

enum Culoare { ALB = 0, NEGRU = 1 };
const char* numeCuloare[] = { "ALB", "NEGRU" };

class Resursa {
public:
    Resursa()
    {
        InitializeCriticalSection(&sectiune);
        InitializeConditionVariable(&cond);
    }

    ~Resursa()
    {
        DeleteCriticalSection(&sectiune);
    }

    void cere(int culoare)
    {
        EnterCriticalSection(&sectiune);
        unsigned long bilet = urmatorulBilet++;

        while (bilet != biletServit || (inResursa > 0 && culoareCurenta != culoare))
            SleepConditionVariableCS(&cond, &sectiune, INFINITE);

        culoareCurenta = culoare;
        inResursa++;
        biletServit++;

        WakeAllConditionVariable(&cond);
        LeaveCriticalSection(&sectiune);
    }

    void elibereaza()
    {
        EnterCriticalSection(&sectiune);
        inResursa--;
        if (inResursa == 0)
            WakeAllConditionVariable(&cond);
        LeaveCriticalSection(&sectiune);
    }

private:
    CRITICAL_SECTION sectiune;
    CONDITION_VARIABLE cond;
    unsigned long urmatorulBilet = 0;
    unsigned long biletServit = 0;
    int inResursa = 0;
    int culoareCurenta = ALB;
};

Resursa resursa;
SRWLOCK lacatAfisare = SRWLOCK_INIT;
int albiIn = 0, negriIn = 0, erori = 0;

struct InfoFir {
    int id;
    int culoare;
    int accesari;
};

void folosesteResursa(InfoFir* f)
{
    AcquireSRWLockExclusive(&lacatAfisare);
    if (f->culoare == ALB) albiIn++;
    else negriIn++;

    if (albiIn > 0 && negriIn > 0) {
        erori++;
        cout << "EROARE: alb si negru simultan in resursa!" << endl;
    }

    cout << "Firul " << setw(2) << f->id << " (" << left << setw(5) << numeCuloare[f->culoare]
         << right << ") foloseste resursa  [albi: " << albiIn << ", negri: " << negriIn << "]" << endl;
    ReleaseSRWLockExclusive(&lacatAfisare);

    Sleep(10 + rand() % 40);

    AcquireSRWLockExclusive(&lacatAfisare);
    if (f->culoare == ALB) albiIn--;
    else negriIn--;
    ReleaseSRWLockExclusive(&lacatAfisare);
}

DWORD WINAPI fir(LPVOID arg)
{
    InfoFir* f = (InfoFir*)arg;

    for (int i = 0; i < NR_ACCESARI; i++) {
        Sleep(rand() % 50);

        AcquireSRWLockExclusive(&lacatAfisare);
        cout << "Firul " << setw(2) << f->id << " (" << left << setw(5) << numeCuloare[f->culoare]
             << right << ") cere resursa" << endl;
        ReleaseSRWLockExclusive(&lacatAfisare);

        resursa.cere(f->culoare);
        folosesteResursa(f);
        f->accesari++;
        resursa.elibereaza();

        AcquireSRWLockExclusive(&lacatAfisare);
        cout << "Firul " << setw(2) << f->id << " (" << left << setw(5) << numeCuloare[f->culoare]
             << right << ") a eliberat resursa" << endl;
        ReleaseSRWLockExclusive(&lacatAfisare);
    }
    return 0;
}

int main()
{
    HANDLE fire[NR_FIRE];
    InfoFir info[NR_FIRE];

    srand((unsigned)time(NULL));

    for (int i = 0; i < NR_FIRE; i++) {
        info[i].id = i;
        info[i].culoare = rand() % 2;
        info[i].accesari = 0;
        fire[i] = CreateThread(NULL, 0, fir, &info[i], 0, NULL);
    }
    WaitForMultipleObjects(NR_FIRE, fire, TRUE, INFINITE);
    for (int i = 0; i < NR_FIRE; i++)
        CloseHandle(fire[i]);

    cout << endl << "Toate firele au terminat." << endl;
    bool totiAuAvutAcces = true;
    for (int i = 0; i < NR_FIRE; i++) {
        cout << "Firul " << setw(2) << i << " (" << left << setw(5) << numeCuloare[info[i].culoare]
             << right << ") a folosit resursa de " << info[i].accesari << " ori" << endl;
        if (info[i].accesari != NR_ACCESARI) totiAuAvutAcces = false;
    }
    cout << "Erori de excludere: " << erori << endl;
    if (totiAuAvutAcces)
        cout << "Toate firele au primit acces (fara starvation)." << endl;
    else
        cout << "Unele fire nu au primit acces!" << endl;
    return 0;
}
