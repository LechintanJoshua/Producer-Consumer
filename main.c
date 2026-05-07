#include <stdio.h>
#include <pthread.h>
// Am includ pthread.h pentru:
// - pthread-mutex_t
// - pthread_cond_t
#include <stdlib.h>
// Am inclus stdlib.h pentru:
// - exit()
// - srand()
#include <time.h>
// Am inclus time.h pentru:
// - time()
#include <stdbool.h>
// Am includ stdbool.h pentru:
// - true
// - false
#include <unistd.h>
// Am inclus unistd.h pentru:
// - sleep()

// Macrodefinitii
#define THREAD_NUM 5
#define TIMER 5
#define SIZE 100
#define N 50

// Structura care va fi partajata de threaduri
// Citirea din acest buffer v-a functiona pe stilul FIFO
// reprezinta o coada,
// voi folosi in si out
// in va fi pentru scriere iar out va fi pentru citire
// ambele vor creste (var + 1) % SIZE
// cand ajung la final o vor lua de la inceput, deci va fi un 
// Buffer cicular
typedef struct SharedData {
    int buffer[SIZE];
    int count;
    int in;
    int out;
    bool done;
    pthread_mutex_t mux;
    pthread_cond_t cond_not_full;
    pthread_cond_t cond_not_empty;
} SharedData;

// Declararea functiilor
void killed(const char*);
void initialize_struct(SharedData*);
void destroy_mux_cond(SharedData*);
void* producer(__attribute_maybe_unused__ void*);
void* consumer(__attribute_maybe_unused__ void*);
void create_threads(pthread_t*, SharedData*);
void broadcast_ending(SharedData*);
void sync_threads(pthread_t*);

int main (void) {
    // setez seed-ul pentru rand la timpul actual
    // ca sa imi genereze de fiecare data un nr aleator
    // non determinist
    srand(time(NULL));

    pthread_t th[THREAD_NUM];
    SharedData sd;
    initialize_struct(&sd);
    create_threads(th, &sd);

    // Voi lasa producatorii si consumatorii sa functioneze
    // pentru 5 secunde
    sleep(TIMER);
    broadcast_ending(&sd);

    sync_threads(th);
    destroy_mux_cond(&sd);

    return 0;
}

// Functie pentru afisarea unei erori si oprirea executiei
void killed (const char* msg) {
    perror(msg);
    exit(1);
}

// Functie pentru initializarea datelor din structura
void initialize_struct(SharedData* sd) {
    sd->count = 0;
    sd->in = 0;
    sd->out = 0;
    sd->done = false;
    pthread_mutex_init(&sd->mux, NULL);
    pthread_cond_init(&sd->cond_not_full, NULL);
    pthread_cond_init(&sd->cond_not_empty, NULL);
}

// Functie pentru distrugerea mutex-ului
// si a variabilelor de conditie din structura
void destroy_mux_cond(SharedData* sd) {
    pthread_mutex_destroy(&sd->mux);
    pthread_cond_destroy(&sd->cond_not_full);
    pthread_cond_destroy(&sd->cond_not_empty);
}

// Functie pentru popularea buffer-ului
// va genera numere aleatoare de la 0 - 100
void* producer (void* arg) {
    while (true) {
        SharedData* sd = (SharedData*) arg;
        int num = rand() % 100;

        // intru in zona critica
        // blochez accesul cu mutex
        pthread_mutex_lock(&sd->mux);

        // Astept pana cand buffer-ul nu mai este plin
        // si pana nu s-a gatat timpul
        while (sd->count == SIZE && !sd->done) {
            pthread_cond_wait(&sd->cond_not_full, &sd->mux);
        }

        // s-a gatat timpul, iesire din zona critica si bucla
        if (sd->done) {
            pthread_mutex_unlock(&sd->mux);
            break;
        }

        sd->buffer[sd->in] = num;

        printf("Thread-ul producator: %lu a adaugat %2d la indexul %d\n", (unsigned long)pthread_self(), num, sd->in);

        // incrementez count
        ++sd->count;
        // incrementez indexul de scris
        sd->in = (sd->in + 1) % SIZE;

        // Semnalez ca buffer-ul nu mai este gol
        pthread_cond_signal(&sd->cond_not_empty);
        // Ies din regiunea critica si deblochez accesul
        pthread_mutex_unlock(&sd->mux);
    }

    return NULL;
}

// Functie pentru citirea din buffer
void* consumer (void* arg) {
    while (true) {
        SharedData* sd = (SharedData*) arg;

        // intru in regiunea critica si blochez accesul
        pthread_mutex_lock(&sd->mux);

        // Astept pana cand buffer-ul nu mai este gol
        // si nu s-a terminat timpul
        while (sd->count == 0 && !sd->done) {            
            pthread_cond_wait(&sd->cond_not_empty, &sd->mux);
        }

        // s-a terminat timpul si s-a citit tot din coada
        // ies din regiunea critica si bucla
        if (sd->done && sd->count == 0) {
            pthread_mutex_unlock(&sd->mux);
            break;
        }

        int num = sd->buffer[sd->out];

        printf("Thread-ul consumator: %lu a extras %2d de la indexul %d\n", (unsigned long)pthread_self(), num, sd->out);

        // decrementez counter-ul
        --sd->count;
        // incrementez indexul de citire
        sd->out = (sd->out + 1) % SIZE;

        // Semnalez ca buffer-ul nu mai este plin
        pthread_cond_signal(&sd->cond_not_full);
        // Ies din regiunea critica si deblochez accesul
        pthread_mutex_unlock(&sd->mux);
    }

    return NULL;
}

// Functie pentru crearea si initializarea thread-urilor
// Vor fi 2 thread-uri asignate ca produceri,
// si 3 thread-uri asignate drept consumatori
void create_threads(pthread_t *th, SharedData* sd) {
    // creez cele 5 thread-uri
    for (int i = 0; i < THREAD_NUM; ++i) {
        // verific pentru fiecare daca crearea a esuat,
        // daca da, opresc executia
        if (i == 1 || i == 2) {
            if (pthread_create(&th[i], NULL, producer, (void*) sd) != 0) {
                killed("Thread create failed");
            }
        } else {
            if (pthread_create(&th[i], NULL, consumer, (void*) sd) != 0) {
                killed("Thread create failed");
            }
        }
    }
}

// Functie pentru sincronizarea thread-urilor
void sync_threads(pthread_t* th) {
    // sincronizez thread-urile
    for (int i = 0; i < THREAD_NUM; ++i) {
        // verific pentru fiecare daca sincronizarea a esuat,
        // daca da, opresc executia
        if (pthread_join(th[i], NULL) != 0) {
            killed("Thread join failed");
        }
    }
}

// Functie pentru initiere opririi executiei
// Opreste toate thread-urile
void broadcast_ending(SharedData* sd) {
    // intru in regiunea critica
    pthread_mutex_lock(&sd->mux);
    // transmit conditia la toti
    pthread_cond_broadcast(&sd->cond_not_full);
    pthread_cond_broadcast(&sd->cond_not_empty);
    // setez flag-ul la true
    sd->done = true;
    pthread_mutex_unlock(&sd->mux);
}