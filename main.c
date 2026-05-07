#include <stdio.h>
#include <pthread.h>
// Am includ pthread.h pentru:
// - pthread-mutex_t
// - pthread_cond_t
#include <stdlib.h>
// Am inclus stdlib.h pentru:
// - exit()

// Macrodefinitie pentru numarul de threaduri create
#define THREAD_NUM 5

// Structura care va fi partajata de threaduri
typedef struct SharedData {
    int buffer[100];
    int count;
    int in;
    int out;
    pthread_mutex_t mux;
    pthread_cond_t cond_not_full;
    pthread_cond_t cond_not_empty;
} SharedData;

// Declararea functiilor
void killed(const char*);
void initialize_struct(SharedData*);
void destroy_mux_cond(SharedData*);
void* producer(void*);
void* consumer(void*);
void create_threads(pthread_t*, SharedData*);
void sync_threads(pthread_t*);

int main (void) {
    pthread_t th[THREAD_NUM];
    SharedData sd;
    initialize_struct(&sd);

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

void* producer (void* arg) {

}

void* consumer (void* arg) {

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