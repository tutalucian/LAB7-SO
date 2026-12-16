#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <pthread.h>
#include <unistd.h>

using namespace std;

const int NR_FIRE = 10;
const int NR_ACCESARI = 5;

enum Culoare { ALB = 0, NEGRU = 1 };
const char* numeCuloare[] = { "ALB", "NEGRU" };

class Resursa {
public:
    void cere(int culoare)
    {
        pthread_mutex_lock(&mutex);
        unsigned long bilet = urmatorulBilet++;

        while (bilet != biletServit || (inResursa > 0 && culoareCurenta != culoare))
            pthread_cond_wait(&cond, &mutex);

        culoareCurenta = culoare;
        inResursa++;
        biletServit++;

        pthread_cond_broadcast(&cond);
        pthread_mutex_unlock(&mutex);
    }

    void elibereaza()
    {
        pthread_mutex_lock(&mutex);
        inResursa--;
        if (inResursa == 0)
            pthread_cond_broadcast(&cond);
        pthread_mutex_unlock(&mutex);
    }

private:
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
    unsigned long urmatorulBilet = 0;
    unsigned long biletServit = 0;
    int inResursa = 0;
    int culoareCurenta = ALB;
};

Resursa resursa;
pthread_mutex_t mutexAfisare = PTHREAD_MUTEX_INITIALIZER;
int albiIn = 0, negriIn = 0, erori = 0;

struct InfoFir {
    int id;
    int culoare;
    int accesari;
};

void folosesteResursa(InfoFir* f)
{
    pthread_mutex_lock(&mutexAfisare);
    if (f->culoare == ALB) albiIn++;
    else negriIn++;

    if (albiIn > 0 && negriIn > 0) {
        erori++;
        cout << "EROARE: alb si negru simultan in resursa!" << endl;
    }

    cout << "Firul " << setw(2) << f->id << " (" << left << setw(5) << numeCuloare[f->culoare]
         << right << ") foloseste resursa  [albi: " << albiIn << ", negri: " << negriIn << "]" << endl;
    pthread_mutex_unlock(&mutexAfisare);

    usleep(1000 * (10 + rand() % 40));

    pthread_mutex_lock(&mutexAfisare);
    if (f->culoare == ALB) albiIn--;
    else negriIn--;
    pthread_mutex_unlock(&mutexAfisare);
}

void* fir(void* arg)
{
    InfoFir* f = (InfoFir*)arg;

    for (int i = 0; i < NR_ACCESARI; i++) {
        usleep(1000 * (rand() % 50));

        pthread_mutex_lock(&mutexAfisare);
        cout << "Firul " << setw(2) << f->id << " (" << left << setw(5) << numeCuloare[f->culoare]
             << right << ") cere resursa" << endl;
        pthread_mutex_unlock(&mutexAfisare);

        resursa.cere(f->culoare);
        folosesteResursa(f);
        f->accesari++;
        resursa.elibereaza();

        pthread_mutex_lock(&mutexAfisare);
        cout << "Firul " << setw(2) << f->id << " (" << left << setw(5) << numeCuloare[f->culoare]
             << right << ") a eliberat resursa" << endl;
        pthread_mutex_unlock(&mutexAfisare);
    }
    return NULL;
}

int main()
{
    pthread_t fire[NR_FIRE];
    InfoFir info[NR_FIRE];

    srand((unsigned)time(NULL));

    for (int i = 0; i < NR_FIRE; i++) {
        info[i].id = i;
        info[i].culoare = rand() % 2;
        info[i].accesari = 0;
        pthread_create(&fire[i], NULL, fir, &info[i]);
    }
    for (int i = 0; i < NR_FIRE; i++)
        pthread_join(fire[i], NULL);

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
