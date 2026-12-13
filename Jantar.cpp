
// Compilar: g++ -std=c++20 -pthread 01_jantar_dos_filosofos.cpp -o filosofos
#include <chrono>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>
#include <vector>
#include <algorithm>

constexpr int N_FILOSOFOS = 5;
constexpr int REFEICOES   = 3;   // quantas vezes cada filósofo come

std::mutex garfos[N_FILOSOFOS];  // um mutex por garfo
std::mutex mtx_saida;            // evita saída embaralhada no terminal

void log(const std::string& msg) {
    std::lock_guard<std::mutex> lk(mtx_saida);
    std::cout << msg << std::endl;
}

void dormir_aleatorio(int min_ms, int max_ms) {
    thread_local std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<int> dist(min_ms, max_ms);
    std::this_thread::sleep_for(std::chrono::milliseconds(dist(gen)));
}

void filosofo(int id) {
    int esq = id;
    int dir = (id + 1) % N_FILOSOFOS;
    int primeiro = std::min(esq, dir);   // sempre o menor primeiro
    int segundo  = std::max(esq, dir);

    for (int i = 1; i <= REFEICOES; ++i) {
        log("[Filosofo " + std::to_string(id) + "] Pensando...");
        dormir_aleatorio(200, 600);

        log("[Filosofo " + std::to_string(id) + "] Com fome.");
        garfos[primeiro].lock();
        garfos[segundo].lock();

        log("[Filosofo " + std::to_string(id) + "] COMENDO (refeicao " +
            std::to_string(i) + "/" + std::to_string(REFEICOES) + ") com garfos " +
            std::to_string(primeiro) + " e " + std::to_string(segundo));
        dormir_aleatorio(300, 700);

        garfos[segundo].unlock();
        garfos[primeiro].unlock();
        log("[Filosofo " + std::to_string(id) + "] Soltou os garfos.");
    }
    log("[Filosofo " + std::to_string(id) + "] Terminou todas as refeicoes.");
}

int main() {
    std::vector<std::thread> threads;
    for (int i = 0; i < N_FILOSOFOS; ++i)w
        threads.emplace_back(filosofo, i);
    for (auto& t : threads) t.join();
    std::cout << "Simulacao encerrada." << std::endl;
    return 0;
}
