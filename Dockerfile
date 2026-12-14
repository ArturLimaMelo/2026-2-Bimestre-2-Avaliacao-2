FROM gcc:13
WORKDIR /app
COPY src/ .
RUN g++ -pthread -std=c++20 Jantar.cpp -o filosofos
RUN g++ -pthread -std=c++20 produtorConsumidor.cpp -o produtor_consumidor
RUN g++ -pthread -std=c++20 LeitorEscritor.cpp -o leitores_escritores
RUN g++ -pthread -std=c++20 Barbeiro.cpp -o barbeiro

CMD ["./filosofos"]
