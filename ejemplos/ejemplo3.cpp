// ejemplo3.cpp
// Corrida de ejemplo 3: ELIMINAR y casos limite.
// Fabricio Phillips Castro - C21928
//
// Inserta dos negocios, elimina uno, consulta uno ya borrado, intenta
// eliminar uno inexistente y prueba comandos mal formados.
//
// Compilacion: g++ -std=c++17 ejemplo3.cpp -o ejemplo3
// Uso:         ./ejemplo3 [host] [puerto]   (por defecto 127.0.0.1 5050)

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

    std::cout << "=== Ejemplo 3: ELIMINAR y casos limite ===\n";

    std::vector<std::string> comandos = {
        "INSERTAR 'Perimercados San Pedro' -84.052 9.936",
        "INSERTAR 'Fresh Market Rohrmoser' -84.121 9.945",
        "CONSULTAR 'Perimercados San Pedro'",
        "ELIMINAR 'Perimercados San Pedro'",
        "CONSULTAR 'Perimercados San Pedro'",   // ya eliminado -> error
        "ELIMINAR 'No Existe'",                  // inexistente -> error
        "INSERTAR Sin Comillas -84.0 9.0",       // sin comillas -> error
        "COMANDO_INVALIDO 'X' 1 2",              // comando desconocido -> error
        "CONSULTAR 'Fresh Market Rohrmoser'",
    };

    for (const auto &c : comandos) enviar(fd, c);

    close(fd);
    return 0;
}
