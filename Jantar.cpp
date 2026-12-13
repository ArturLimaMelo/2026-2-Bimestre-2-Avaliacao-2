#include <pthread.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>

#define N_FILOSOFOS 5
#define REFEICOES   3

pthread_mutex_t garfos[N_FILOSOFOS];   // um mutex por garfo
pthread_mutex_t mtx_saida = PTHREAD_MUTEX_INITIALIZER;

void dormir_ms(int min_ms, int max_ms, unsigned* seed) {
    int ms = min_ms + rand_r(seed) % (max_ms - min_ms + 1);
    usleep(ms * 1000);
}

void* filosofo(void* arg) {
    int id = (int)(intptr_t)arg;
    unsigned seed = (unsigned)id * 7919u + 1;

    int esq = id;
    int dir = (id + 1) % N_FILOSOFOS;
    int primeiro = esq < dir ? esq : dir;   // sempre o menor primeiro
    int segundo  = esq < dir ? dir : esq;

    for (int i = 1; i <= REFEICOES; i++) {
        pthread_mutex_lock(&mtx_saida);
        printf("[Filosofo %d] Pensando...\n", id);
        pthread_mutex_unlock(&mtx_saida);
        dormir_ms(200, 600, &seed);

        pthread_mutex_lock(&mtx_saida);
        printf("[Filosofo %d] Com fome.\n", id);
        pthread_mutex_unlock(&mtx_saida);

        pthread_mutex_lock(&garfos[primeiro]);
        pthread_mutex_lock(&garfos[segundo]);

        pthread_mutex_lock(&mtx_saida);
        printf("[Filosofo %d] COMENDO (refeicao %d/%d) com garfos %d e %d\n",
               id, i, REFEICOES, primeiro, segundo);
        pthread_mutex_unlock(&mtx_saida);
        dormir_ms(300, 700, &seed);

        pthread_mutex_unlock(&garfos[segundo]);
        pthread_mutex_unlock(&garfos[primeiro]);

        pthread_mutex_lock(&mtx_saida);
        printf("[Filosofo %d] Soltou os garfos.\n", id);
        pthread_mutex_unlock(&mtx_saida);
    }
    return NULL;
}

int main() {
    pthread_t threads[N_FILOSOFOS];

    for (int i = 0; i < N_FILOSOFOS; i++)
        pthread_mutex_init(&garfos[i], NULL);

    for (int i = 0; i < N_FILOSOFOS; i++)
        pthread_create(&threads[i], NULL, filosofo, (void*)(intptr_t)i);
    for (int i = 0; i < N_FILOSOFOS; i++)
        pthread_join(threads[i], NULL);

    for (int i = 0; i < N_FILOSOFOS; i++)
        pthread_mutex_destroy(&garfos[i]);

    printf("Simulacao encerrada.\n");
    return 0;
}
