
// Compilar: g++ -std=c++20 -pthread 03_leitores_escritores.cpp -o leitesc
#include <chrono>
#include <iostream>
#include <random>
#include <semaphore>
#include <mutex>
#include <thread>
#include <vector>

constexpr int N_LEITORES   = 4;
constexpr int N_ESCRITORES = 2;
constexpr int ACESSOS      = 4;

std::binary_semaphore mutex_cont(1);
std::binary_semaphore banco(1);
int n_leitores = 0;

int dado_compartilhado = 0;   // o "banco de dados"
std::mutex mtx_saida;

void log(const std::string& msg) {
    std::lock_guard<std::mutex> lk(mtx_saida);
    std::cout << msg << std::endl;
}

void dormir_aleatorio(int min_ms, int max_ms) {
    thread_local std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<int> dist(min_ms, max_ms);
    std::this_thread::sleep_for(std::chrono::milliseconds(dist(gen)));
}

void leitor(int id) {
    for (int i = 0; i < ACESSOS; ++i) {
        dormir_aleatorio(100, 500);

        // --- entrada ---
        mutex_cont.acquire();
        if (++n_leitores == 1) banco.acquire();   // primeiro leitor bloqueia escritores
        mutex_cont.release();

        // --- leitura (concorrente com outros leitores) ---
        log("[Leitor " + std::to_string(id) + "] Lendo valor = " +
            std::to_string(dado_compartilhado) + " (leitores ativos: " +
            std::to_string(n_leitores) + ")");
        dormir_aleatorio(200, 500);

        // --- saída ---
        mutex_cont.acquire();
        if (--n_leitores == 0) banco.release();   // último leitor libera escritores
        mutex_cont.release();
    }
    log("[Leitor " + std::to_string(id) + "] Terminou.");
}

void escritor(int id) {
    for (int i = 0; i < ACESSOS; ++i) {
        dormir_aleatorio(300, 800);

        banco.acquire();                          // acesso exclusivo
        ++dado_compartilhado;
        log("[Escritor " + std::to_string(id) + "] ESCREVEU valor = " +
            std::to_string(dado_compartilhado));
        dormir_aleatorio(300, 600);
        banco.release();
    }
    log("[Escritor " + std::to_string(id) + "] Terminou.");
}

int main() {
    std::vector<std::thread> threads;
    for (int i = 1; i <= N_LEITORES; ++i)   threads.emplace_back(leitor, i);
    for (int i = 1; i <= N_ESCRITORES; ++i) threads.emplace_back(escritor, i);
    for (auto& t : threads) t.join();
    std::cout << "Simulacao encerrada. Valor final = " << dado_compartilhado << std::endl;
    return 0;
}
