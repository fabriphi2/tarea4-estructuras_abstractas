// servidor.cpp
// Tarea 4: Protocolo de conexion a base de datos.
// Fabricio Phillips Castro - C21928
//
// Recibe comandos por un socket TCP y los refleja en una base de datos
// SQLite (IE0217.db, tabla Negocios).
//
// Protocolo:
//   INSERTAR '<nombre>' <longitud> <latitud>
//   ACTUALIZAR LAT '<nombre>' <latitud>
//   ACTUALIZAR LON '<nombre>' <longitud>
//   ELIMINAR '<nombre>'
//   CONSULTAR '<nombre>'
//
// Compilacion: g++ -std=c++17 servidor.cpp -o servidor -lsqlite3
// Uso:         ./servidor [puerto]     (puerto por defecto: 5050)

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <sqlite3.h>

static const char *DB_NAME = "IE0217.db";
static const int DEFAULT_PORT = 5050;

// --- Base de datos ---

// Abre (creando si no existe) la base de datos y crea la tabla Negocios.
static sqlite3 *abrirBaseDeDatos() {
    sqlite3 *db = nullptr;
    if (sqlite3_open(DB_NAME, &db) != SQLITE_OK) {
        std::cerr << "Error al abrir la base de datos: " << sqlite3_errmsg(db)
                  << std::endl;
        if (db) sqlite3_close(db);
        return nullptr;
    }

    const char *crearTabla =
        "CREATE TABLE IF NOT EXISTS Negocios ("
        "  ID       INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  Nombre   TEXT  NOT NULL,"
        "  Longitud REAL  NOT NULL,"
        "  Latitud  REAL  NOT NULL"
        ");";

    char *errMsg = nullptr;
    if (sqlite3_exec(db, crearTabla, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "Error al crear la tabla: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        sqlite3_close(db);
        return nullptr;
    }
    return db;
}

// INSERTAR
static std::string insertar(sqlite3 *db, const std::string &nombre,
                            double longitud, double latitud) {
    const char *sql =
        "INSERT INTO Negocios (Nombre, Longitud, Latitud) VALUES (?, ?, ?);";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return std::string("ERROR: ") + sqlite3_errmsg(db);

    sqlite3_bind_text(stmt, 1, nombre.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 2, longitud);
    sqlite3_bind_double(stmt, 3, latitud);

    std::string respuesta;
    if (sqlite3_step(stmt) == SQLITE_DONE) {
        std::ostringstream os;
        os << "OK: Negocio '" << nombre << "' insertado con ID "
           << sqlite3_last_insert_rowid(db) << ".";
        respuesta = os.str();
    } else {
        respuesta = std::string("ERROR: ") + sqlite3_errmsg(db);
    }
    sqlite3_finalize(stmt);
    return respuesta;
}

// ACTUALIZAR LAT / ACTUALIZAR LON
static std::string actualizarCampo(sqlite3 *db, const std::string &campo,
                                   const std::string &nombre, double valor) {
    std::string sql = "UPDATE Negocios SET " + campo + " = ? WHERE Nombre = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)
        return std::string("ERROR: ") + sqlite3_errmsg(db);

    sqlite3_bind_double(stmt, 1, valor);
    sqlite3_bind_text(stmt, 2, nombre.c_str(), -1, SQLITE_TRANSIENT);

    std::string respuesta;
    if (sqlite3_step(stmt) == SQLITE_DONE) {
        if (sqlite3_changes(db) == 0) {
            respuesta = "ERROR: No existe un negocio con nombre '" + nombre + "'.";
        } else {
            std::ostringstream os;
            os << "OK: " << campo << " de '" << nombre << "' actualizada a "
               << valor << ".";
            respuesta = os.str();
        }
    } else {
        respuesta = std::string("ERROR: ") + sqlite3_errmsg(db);
    }
    sqlite3_finalize(stmt);
    return respuesta;
}

// ELIMINAR
static std::string eliminar(sqlite3 *db, const std::string &nombre) {
    const char *sql = "DELETE FROM Negocios WHERE Nombre = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return std::string("ERROR: ") + sqlite3_errmsg(db);

    sqlite3_bind_text(stmt, 1, nombre.c_str(), -1, SQLITE_TRANSIENT);

    std::string respuesta;
    if (sqlite3_step(stmt) == SQLITE_DONE) {
        if (sqlite3_changes(db) == 0)
            respuesta = "ERROR: No existe un negocio con nombre '" + nombre + "'.";
        else
            respuesta = "OK: Negocio '" + nombre + "' eliminado.";
    } else {
        respuesta = std::string("ERROR: ") + sqlite3_errmsg(db);
    }
    sqlite3_finalize(stmt);
    return respuesta;
}

// CONSULTAR
static std::string consultar(sqlite3 *db, const std::string &nombre) {
    const char *sql =
        "SELECT ID, Nombre, Longitud, Latitud FROM Negocios WHERE Nombre = ?;";
    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
        return std::string("ERROR: ") + sqlite3_errmsg(db);

    sqlite3_bind_text(stmt, 1, nombre.c_str(), -1, SQLITE_TRANSIENT);

    std::string respuesta;
    bool encontrado = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        encontrado = true;
        int id = sqlite3_column_int(stmt, 0);
        const unsigned char *n = sqlite3_column_text(stmt, 1);
        double lon = sqlite3_column_double(stmt, 2);
        double lat = sqlite3_column_double(stmt, 3);
        std::ostringstream os;
        os << "OK: ID=" << id << " Nombre='" << (n ? (const char *)n : "")
           << "' Longitud=" << lon << " Latitud=" << lat;
        if (!respuesta.empty()) respuesta += "\n";
        respuesta += os.str();
    }
    sqlite3_finalize(stmt);

    if (!encontrado)
        respuesta = "ERROR: No existe un negocio con nombre '" + nombre + "'.";
    return respuesta;
}

// --- Parseo del protocolo ---

// Extrae un nombre entre comillas simples desde la posicion pos.
static bool extraerNombre(const std::string &linea, size_t &pos,
                          std::string &nombre) {
    while (pos < linea.size() && std::isspace((unsigned char)linea[pos])) pos++;
    if (pos >= linea.size() || linea[pos] != '\'') return false;
    pos++;
    size_t inicio = pos;
    while (pos < linea.size() && linea[pos] != '\'') pos++;
    if (pos >= linea.size()) return false;
    nombre = linea.substr(inicio, pos - inicio);
    pos++;
    return true;
}

// Lee un token (texto sin espacios) desde pos.
static bool leerToken(const std::string &linea, size_t &pos, std::string &tok) {
    while (pos < linea.size() && std::isspace((unsigned char)linea[pos])) pos++;
    if (pos >= linea.size()) return false;
    size_t inicio = pos;
    while (pos < linea.size() && !std::isspace((unsigned char)linea[pos])) pos++;
    tok = linea.substr(inicio, pos - inicio);
    return true;
}

// Convierte un token a double (admite signo y decimales).
static bool aDouble(const std::string &tok, double &valor) {
    try {
        size_t idx = 0;
        valor = std::stod(tok, &idx);
        return idx == tok.size();
    } catch (...) {
        return false;
    }
}

// Procesa una linea de comando y devuelve la respuesta.
static std::string procesarComando(sqlite3 *db, const std::string &lineaCruda) {
    std::string linea = lineaCruda;
    while (!linea.empty() &&
           (linea.back() == '\r' || linea.back() == '\n' || linea.back() == ' '))
        linea.pop_back();
    if (linea.empty()) return "";

    size_t pos = 0;
    std::string comando;
    if (!leerToken(linea, pos, comando)) return "ERROR: Comando vacio.";

    if (comando == "INSERTAR") {
        std::string nombre;
        if (!extraerNombre(linea, pos, nombre))
            return "ERROR: Nombre invalido o faltante (use comillas simples).";
        std::string tLon, tLat;
        if (!leerToken(linea, pos, tLon) || !leerToken(linea, pos, tLat))
            return "ERROR: INSERTAR requiere <longitud> y <latitud>.";
        double lon, lat;
        if (!aDouble(tLon, lon)) return "ERROR: Longitud invalida: " + tLon;
        if (!aDouble(tLat, lat)) return "ERROR: Latitud invalida: " + tLat;
        return insertar(db, nombre, lon, lat);
    }

    if (comando == "ACTUALIZAR") {
        std::string sub;
        if (!leerToken(linea, pos, sub))
            return "ERROR: ACTUALIZAR requiere LAT o LON.";
        std::string nombre;
        if (!extraerNombre(linea, pos, nombre))
            return "ERROR: Nombre invalido o faltante (use comillas simples).";
        std::string tVal;
        if (!leerToken(linea, pos, tVal))
            return "ERROR: ACTUALIZAR requiere un valor.";
        double val;
        if (!aDouble(tVal, val)) return "ERROR: Valor invalido: " + tVal;
        if (sub == "LAT") return actualizarCampo(db, "Latitud", nombre, val);
        if (sub == "LON") return actualizarCampo(db, "Longitud", nombre, val);
        return "ERROR: Subcomando de ACTUALIZAR desconocido: " + sub;
    }

    if (comando == "ELIMINAR") {
        std::string nombre;
        if (!extraerNombre(linea, pos, nombre))
            return "ERROR: Nombre invalido o faltante (use comillas simples).";
        return eliminar(db, nombre);
    }

    if (comando == "CONSULTAR") {
        std::string nombre;
        if (!extraerNombre(linea, pos, nombre))
            return "ERROR: Nombre invalido o faltante (use comillas simples).";
        return consultar(db, nombre);
    }

    return "ERROR: Comando desconocido: " + comando;
}

// --- Servidor TCP ---

// Atiende una conexion: lee comandos linea por linea y responde a cada uno.
static void atenderCliente(int clienteFd, sqlite3 *db) {
    std::string buffer;
    char temp[1024];
    ssize_t n;
    while ((n = recv(clienteFd, temp, sizeof(temp), 0)) > 0) {
        buffer.append(temp, n);
        size_t salto;
        while ((salto = buffer.find('\n')) != std::string::npos) {
            std::string linea = buffer.substr(0, salto);
            buffer.erase(0, salto + 1);
            std::string respuesta = procesarComando(db, linea);
            if (!respuesta.empty()) {
                respuesta += "\n";
                send(clienteFd, respuesta.c_str(), respuesta.size(), 0);
            }
        }
    }
    // Ultimo comando sin salto de linea final, si quedo pendiente.
    if (!buffer.empty()) {
        std::string respuesta = procesarComando(db, buffer);
        if (!respuesta.empty()) {
            respuesta += "\n";
            send(clienteFd, respuesta.c_str(), respuesta.size(), 0);
        }
    }
    close(clienteFd);
}

int main(int argc, char *argv[]) {
    int puerto = DEFAULT_PORT;
    if (argc >= 2) puerto = std::atoi(argv[1]);

    sqlite3 *db = abrirBaseDeDatos();
    if (!db) return 1;

    int servidorFd = socket(AF_INET, SOCK_STREAM, 0);
    if (servidorFd < 0) {
        std::cerr << "Error al crear el socket." << std::endl;
        sqlite3_close(db);
        return 1;
    }

    int opt = 1;
    setsockopt(servidorFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in direccion{};
    direccion.sin_family = AF_INET;
    direccion.sin_addr.s_addr = INADDR_ANY;
    direccion.sin_port = htons(puerto);

    if (bind(servidorFd, (sockaddr *)&direccion, sizeof(direccion)) < 0) {
        std::cerr << "Error en bind al puerto " << puerto << "." << std::endl;
        close(servidorFd);
        sqlite3_close(db);
        return 1;
    }

    if (listen(servidorFd, 5) < 0) {
        std::cerr << "Error en listen." << std::endl;
        close(servidorFd);
        sqlite3_close(db);
        return 1;
    }

    std::cout << "Servidor escuchando en el puerto " << puerto << "..."
              << std::endl;
    std::cout << "Base de datos: " << DB_NAME << std::endl;

    while (true) {
        sockaddr_in cliente{};
        socklen_t len = sizeof(cliente);
        int clienteFd = accept(servidorFd, (sockaddr *)&cliente, &len);
        if (clienteFd < 0) {
            std::cerr << "Error en accept." << std::endl;
            continue;
        }
        std::cout << "Cliente conectado desde "
                  << inet_ntoa(cliente.sin_addr) << ":"
                  << ntohs(cliente.sin_port) << std::endl;
        atenderCliente(clienteFd, db);
        std::cout << "Cliente desconectado." << std::endl;
    }

    close(servidorFd);
    sqlite3_close(db);
    return 0;
}
