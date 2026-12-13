#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>

#define N_LEITORES   4
#define N_ESCRITORES 2
#define ACESSOS      4

pthread_mutex_t mutex_cont = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mtx_saida  = PTHREAD_MUTEX_INITIALIZER;
sem_t banco;
int n_leitores = 0;
int dado_compartilhado = 0;

void dormir_ms(int min_ms, int max_ms, unsigned* seed) {
    int ms = min_ms + rand_r(seed) % (max_ms - min_ms + 1);
    usleep(ms * 1000);
}

void* leitor(void* arg) {
    int id = (int)(intptr_t)arg;
    unsigned seed = (unsigned)id * 13u + 7;

    for (int i = 0; i < ACESSOS; i++) {
        dormir_ms(100, 500, &seed);

        // --- entrada ---
        pthread_mutex_lock(&mutex_cont);
        n_leitores++;
        if (n_leitores == 1) sem_wait(&banco);   // 1o leitor bloqueia escritores
        int ativos = n_leitores;
        pthread_mutex_unlock(&mutex_cont);

        // --- leitura (concorrente com outros leitores) ---
        pthread_mutex_lock(&mtx_saida);
        printf("[Leitor %d] Lendo valor = %d (leitores ativos: %d)\n",
               id, dado_compartilhado, ativos);
        pthread_mutex_unlock(&mtx_saida);
        dormir_ms(200, 500, &seed);

        // --- saida ---
        pthread_mutex_lock(&mutex_cont);
        n_leitores--;
        if (n_leitores == 0) sem_post(&banco);   // ultimo leitor libera escritores
        pthread_mutex_unlock(&mutex_cont);
    }
    return NULL;
}

void* escritor(void* arg) {
    int id = (int)(intptr_t)arg;
    unsigned seed = (unsigned)id * 29u + 11;

    for (int i = 0; i < ACESSOS; i++) {
        dormir_ms(300, 800, &seed);

        sem_wait(&banco);                        // acesso exclusivo
        dado_compartilhado++;
        pthread_mutex_lock(&mtx_saida);
        printf("[Escritor %d] ESCREVEU valor = %d\n", id, dado_compartilhado);
        pthread_mutex_unlock(&mtx_saida);
        dormir_ms(300, 600, &seed);
        sem_post(&banco);
    }
    return NULL;
}

int main() {
    pthread_t l[N_LEITORES], e[N_ESCRITORES];

    sem_init(&banco, 0, 1);

    for (int i = 0; i < N_LEITORES; i++)
        pthread_create(&l[i], NULL, leitor, (void*)(intptr_t)(i + 1));
    for (int i = 0; i < N_ESCRITORES; i++)
        pthread_create(&e[i], NULL, escritor, (void*)(intptr_t)(i + 1));

    for (int i = 0; i < N_LEITORES; i++)   pthread_join(l[i], NULL);
    for (int i = 0; i < N_ESCRITORES; i++) pthread_join(e[i], NULL);

    sem_destroy(&banco);
    printf("Simulacao encerrada. Valor final = %d\n", dado_compartilhado);
    return 0;
}