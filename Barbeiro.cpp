#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>

#define N_CADEIRAS     3
#define TOTAL_CLIENTES 7

int clientes_esperando = 0;
int encerrar = 0;                       // 1 = barbearia fechando

pthread_mutex_t mtx       = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mtx_saida = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_clientes, sem_barbeiro;

void dormir_ms(int min_ms, int max_ms, unsigned* seed) {
    int ms = min_ms + rand_r(seed) % (max_ms - min_ms + 1);
    usleep(ms * 1000);
}

void* cliente(void* arg) {
    int id = (int)(intptr_t)arg;
    unsigned seed = (unsigned)id * 23u + 9;

    pthread_mutex_lock(&mtx);
    if (clientes_esperando < N_CADEIRAS) {
        clientes_esperando++;
        pthread_mutex_lock(&mtx_saida);
        printf("[Cliente %d] Sentou na espera. Esperando: %d/%d\n",
               id, clientes_esperando, N_CADEIRAS);
        pthread_mutex_unlock(&mtx_saida);
        sem_post(&sem_clientes);        // avisa/acorda o barbeiro
        pthread_mutex_unlock(&mtx);
    } else {
        pthread_mutex_unlock(&mtx);
        pthread_mutex_lock(&mtx_saida);
        printf("[Cliente %d] Sala cheia. Foi embora!\n", id);
        pthread_mutex_unlock(&mtx_saida);
        return NULL;
    }

    sem_wait(&sem_barbeiro);            // espera ser chamado

    pthread_mutex_lock(&mtx_saida);
    printf("[Cliente %d] Cabelo sendo cortado...\n", id);
    pthread_mutex_unlock(&mtx_saida);
    dormir_ms(1000, 2000, &seed);
    pthread_mutex_lock(&mtx_saida);
    printf("[Cliente %d] Corte finalizado, saiu da barbearia.\n", id);
    pthread_mutex_unlock(&mtx_saida);
    return NULL;
}

void* barbeiro(void*) {
    unsigned seed = 42;

    while (1) {
        sem_wait(&sem_clientes);        // dorme se nao ha clientes
        if (encerrar) break;            // acordado so para encerrar

        pthread_mutex_lock(&mtx);
        clientes_esperando--;
        pthread_mutex_lock(&mtx_saida);
        printf("[Barbeiro] Chamou 1 cliente. Vagas livres: %d/%d\n",
               N_CADEIRAS - clientes_esperando, N_CADEIRAS);
        pthread_mutex_unlock(&mtx_saida);
        sem_post(&sem_barbeiro);        // chama o cliente
        pthread_mutex_unlock(&mtx);

        pthread_mutex_lock(&mtx_saida);
        printf("[Barbeiro] Cortando cabelo...\n");
        pthread_mutex_unlock(&mtx_saida);
        dormir_ms(1200, 2200, &seed);
        pthread_mutex_lock(&mtx_saida);
        printf("[Barbeiro] Terminou um corte.\n");
        pthread_mutex_unlock(&mtx_saida);
    }
    printf("[Barbeiro] Fechando a barbearia.\n");
    return NULL;
}

int main() {
    pthread_t t_barbeiro, clientes[TOTAL_CLIENTES];
    unsigned seed = 1;

    sem_init(&sem_clientes, 0, 0);
    sem_init(&sem_barbeiro, 0, 0);

    pthread_create(&t_barbeiro, NULL, barbeiro, NULL);

    for (int i = 0; i < TOTAL_CLIENTES; i++) {
        pthread_create(&clientes[i], NULL, cliente, (void*)(intptr_t)(i + 1));
        dormir_ms(200, 800, &seed);     // chegadas em intervalos variados
    }
    for (int i = 0; i < TOTAL_CLIENTES; i++)
        pthread_join(clientes[i], NULL);

    // Todos os clientes terminaram: acorda o barbeiro para encerrar
    encerrar = 1;
    sem_post(&sem_clientes);
    pthread_join(t_barbeiro, NULL);

    sem_destroy(&sem_clientes);
    sem_destroy(&sem_barbeiro);
    printf("Simulacao encerrada.\n");
    return 0;
}
