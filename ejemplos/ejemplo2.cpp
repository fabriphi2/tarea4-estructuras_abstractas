// ejemplo2.cpp
// Corrida de ejemplo 2: ACTUALIZAR LAT y ACTUALIZAR LON.
// Fabricio Phillips Castro - C21928
//
// Inserta un negocio, actualiza su latitud y longitud (con valores
// negativos) y consulta el resultado.
//
// Compilacion: g++ -std=c++17 ejemplo2.cpp -o ejemplo2
// Uso:         ./ejemplo2 [host] [puerto]   (por defecto 127.0.0.1 5050)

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

    std::cout << "=== Ejemplo 2: ACTUALIZAR LAT y LON ===\n";

    std::vector<std::string> comandos = {
        "INSERTAR 'Walmart Escazu' -84.140 9.920",
        "CONSULTAR 'Walmart Escazu'",
        "ACTUALIZAR LAT 'Walmart Escazu' 9.9255",
        "ACTUALIZAR LON 'Walmart Escazu' -84.1401",
        "CONSULTAR 'Walmart Escazu'",
        "ACTUALIZAR LAT 'Inexistente' 10.0",   // negocio inexistente -> error
    };

    for (const auto &c : comandos) enviar(fd, c);

    close(fd);
    return 0;
}
