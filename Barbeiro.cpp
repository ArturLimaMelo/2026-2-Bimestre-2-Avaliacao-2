
// Compilar: g++ -std=c++20 -pthread 04_barbeiro_dorminhoco.cpp -o barbeiro
#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <random>
#include <semaphore>
#include <thread>
#include <vector>

constexpr int N_CADEIRAS    = 3;
constexpr int TOTAL_CLIENTES = 7;

int clientes_esperando = 0;
std::mutex mtx;
std::counting_semaphore<> sem_clientes(0);
std::counting_semaphore<> sem_barbeiro(0);

std::atomic<bool> encerrar{false};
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

void cliente(int id) {
    {
        std::lock_guard<std::mutex> lk(mtx);
        if (clientes_esperando < N_CADEIRAS) {
            ++clientes_esperando;
            log("[Cliente " + std::to_string(id) + "] Sentou na espera. Esperando: " +
                std::to_string(clientes_esperando) + "/" + std::to_string(N_CADEIRAS));
            sem_clientes.release();      // avisa/acorda o barbeiro
        } else {
            log("[Cliente " + std::to_string(id) + "] Sala cheia. Foi embora!");
            return;
        }
    }

    sem_barbeiro.acquire();              // espera ser chamado

    log("[Cliente " + std::to_string(id) + "] Cabelo sendo cortado...");
    dormir_aleatorio(1000, 2000);
    log("[Cliente " + std::to_string(id) + "] Corte finalizado, saiu da barbearia.");
}

void barbeiro() {
    while (true) {
        sem_clientes.acquire();          // dorme se não há clientes
        if (encerrar) break;             // acordado só para encerrar

        {
            std::lock_guard<std::mutex> lk(mtx);
            --clientes_esperando;
            log("[Barbeiro] Chamou 1 cliente. Vagas livres: " +
                std::to_string(N_CADEIRAS - clientes_esperando) + "/" +
                std::to_string(N_CADEIRAS));
            sem_barbeiro.release();      // chama o cliente
        }

        log("[Barbeiro] Cortando cabelo...");
        dormir_aleatorio(1200, 2200);
        log("[Barbeiro] Terminou um corte.");
    }
    log("[Barbeiro] Fechando a barbearia.");
}

int main() {
    std::thread t_barbeiro(barbeiro);

    std::vector<std::thread> clientes;
    for (int i = 1; i <= TOTAL_CLIENTES; ++i) {
        clientes.emplace_back(cliente, i);
        dormir_aleatorio(200, 800);      // chegadas em intervalos variados
    }
    for (auto& t : clientes) t.join();

    // Todos os clientes saíram: acorda o barbeiro para encerrar
    encerrar = true;
    sem_clientes.release();
    t_barbeiro.join();

    std::cout << "Simulacao encerrada." << std::endl;
    return 0;
}
