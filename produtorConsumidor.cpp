
// Compilar: g++ -std=c++20 -pthread 02_produtor_consumidor.cpp -o prodcons
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>
#include <random>
#include <thread>
#include <vector>

constexpr size_t TAM_BUFFER   = 5;
constexpr int N_PRODUTORES    = 2;
constexpr int N_CONSUMIDORES  = 3;
constexpr int ITENS_POR_PROD  = 6;
constexpr int TOTAL_ITENS     = N_PRODUTORES * ITENS_POR_PROD;

std::queue<int> buffer;
std::mutex mtx;
std::condition_variable nao_cheio, nao_vazio;

int consumidos = 0;              // protegido por mtx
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

void produtor(int id) {
    for (int i = 0; i < ITENS_POR_PROD; ++i) {
        int item = id * 100 + i;     // ex.: produtor 1 -> 100, 101, ...
        dormir_aleatorio(100, 400);  // "produzindo"

        std::unique_lock<std::mutex> lk(mtx);
        nao_cheio.wait(lk, [] { return buffer.size() < TAM_BUFFER; });
        buffer.push(item);
        log("[Produtor " + std::to_string(id) + "] Produziu " + std::to_string(item) +
            " | buffer: " + std::to_string(buffer.size()) + "/" + std::to_string(TAM_BUFFER));
        lk.unlock();
        nao_vazio.notify_one();
    }
}

void consumidor(int id) {
    while (true) {
        std::unique_lock<std::mutex> lk(mtx);
        // Espera haver item OU todos já terem sido consumidos (fim)
        nao_vazio.wait(lk, [] { return !buffer.empty() || consumidos >= TOTAL_ITENS; });

        if (buffer.empty() && consumidos >= TOTAL_ITENS) break;

        int item = buffer.front();
        buffer.pop();
        ++consumidos;
        log("[Consumidor " + std::to_string(id) + "] Consumiu " + std::to_string(item) +
            " | buffer: " + std::to_string(buffer.size()) + "/" + std::to_string(TAM_BUFFER));
        bool acabou = (consumidos >= TOTAL_ITENS);
        lk.unlock();

        nao_cheio.notify_one();
        if (acabou) nao_vazio.notify_all();   // acorda consumidores para encerrarem

        dormir_aleatorio(200, 600);           // "usando" o item
    }
    log("[Consumidor " + std::to_string(id) + "] Encerrando.");
}

int main() {
    std::vector<std::thread> threads;
    for (int i = 1; i <= N_PRODUTORES; ++i)   threads.emplace_back(produtor, i);
    for (int i = 1; i <= N_CONSUMIDORES; ++i) threads.emplace_back(consumidor, i);
    for (auto& t : threads) t.join();
    std::cout << "Simulacao encerrada. Total consumido: " << consumidos << std::endl;
    return 0;
}
