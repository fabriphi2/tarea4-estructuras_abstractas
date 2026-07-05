// ejemplo1.cpp
// Corrida de ejemplo 1: INSERTAR y CONSULTAR.
// Fabricio Phillips Castro - C21928
//
// Cliente TCP que inserta tres negocios y luego los consulta.
//
// Compilacion: g++ -std=c++17 ejemplo1.cpp -o ejemplo1
// Uso:         ./ejemplo1 [host] [puerto]   (por defecto 127.0.0.1 5050)

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

// Conecta al servidor; devuelve el socket o -1 en error.
static int conectar(const std::string &host, int puerto) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    sockaddr_in dir{};
    dir.sin_family = AF_INET;
    dir.sin_port = htons(puerto);
    if (inet_pton(AF_INET, host.c_str(), &dir.sin_addr) <= 0) {
        close(fd);
        return -1;
    }
    if (connect(fd, (sockaddr *)&dir, sizeof(dir)) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

// Envia un comando y muestra la respuesta.
static void enviar(int fd, const std::string &comando) {
    std::string linea = comando + "\n";
    send(fd, linea.c_str(), linea.size(), 0);

    char buffer[2048];
    ssize_t n = recv(fd, buffer, sizeof(buffer) - 1, 0);
    if (n > 0) {
        buffer[n] = '\0';
        std::cout << ">> " << comando << "\n<< " << buffer;
    }
}

int main(int argc, char *argv[]) {
    std::string host = (argc >= 2) ? argv[1] : "127.0.0.1";
    int puerto = (argc >= 3) ? std::atoi(argv[2]) : 5050;

    int fd = conectar(host, puerto);
    if (fd < 0) {
        std::cerr << "No se pudo conectar a " << host << ":" << puerto
                  << std::endl;
        return 1;
    }

    std::cout << "=== Ejemplo 1: INSERTAR y CONSULTAR ===\n";

    std::vector<std::string> comandos = {
        "INSERTAR 'Mas Por Menos' -84.0907 9.9333",
        "INSERTAR 'Auto Mercado' -84.0521 9.9421",
        "INSERTAR 'Pali Central' -84.0810 9.9280",
        "CONSULTAR 'Mas Por Menos'",
        "CONSULTAR 'Auto Mercado'",
        "CONSULTAR 'Pali Central'",
    };

    for (const auto &c : comandos) enviar(fd, c);

    close(fd);
    return 0;
}
