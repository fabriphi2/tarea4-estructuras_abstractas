# Tarea 4: Protocolo de conexión a base de datos

**Fabricio Phillips Castro — C21928**

Programa que recibe comandos de modificación de datos por medio de un **socket
TCP** y los refleja en una base de datos **SQLite**.

El programa crea la base de datos si no existe y crea la tabla `Negocios`, sobre
la cual se ejecutan los comandos del protocolo.

- **Base de datos:** `IE0217.db`
- **Tabla:** `Negocios`

| Nombre   | Tipo  | Notas                              |
|----------|-------|------------------------------------|
| ID       | Int   | Llave primaria, autoincrementada   |
| Nombre   | Text  | Not Null                           |
| Longitud | Float | Not Null                           |
| Latitud  | Float | Not Null                           |

## Protocolo

Las partes de cada comando están separadas por espacios. Los nombres se
delimitan con **comillas simples**. La longitud y la latitud tienen parte entera
y decimal, y pueden ser negativas.

| # | Comando                                        | Descripción                        |
|---|------------------------------------------------|------------------------------------|
| 1 | `INSERTAR '<nombre>' <longitud> <latitud>`     | Inserta un negocio nuevo           |
| 2 | `ACTUALIZAR LAT '<nombre>' <latitud>`          | Actualiza la latitud de un negocio |
| 3 | `ACTUALIZAR LON '<nombre>' <longitud>`         | Actualiza la longitud de un negocio|
| 4 | `ELIMINAR '<nombre>'`                          | Elimina un negocio                 |
| 5 | `CONSULTAR '<nombre>'`                          | Consulta un negocio                |

Ejemplos:

```
INSERTAR 'Mas Por Menos' -84.0907 9.9333
ACTUALIZAR LAT 'Mas Por Menos' 9.9400
ACTUALIZAR LON 'Mas Por Menos' -84.0900
CONSULTAR 'Mas Por Menos'
ELIMINAR 'Mas Por Menos'
```

Cada comando se envía terminado en salto de línea (`\n`). El servidor responde
una línea por comando, con prefijo `OK:` o `ERROR:`.

## Requisitos

- Compilador C++ con soporte C++17 (por ejemplo `g++`).
- Biblioteca de desarrollo de SQLite3.

En Debian/Ubuntu:

```bash
sudo apt-get install g++ libsqlite3-dev sqlite3
```

## Compilación

Con el `Makefile` incluido:

```bash
make          # compila el servidor y los tres ejemplos
```

O manualmente:

```bash
g++ -std=c++17 servidor.cpp -o servidor -lsqlite3
g++ -std=c++17 ejemplos/ejemplo1.cpp -o ejemplos/ejemplo1
g++ -std=c++17 ejemplos/ejemplo2.cpp -o ejemplos/ejemplo2
g++ -std=c++17 ejemplos/ejemplo3.cpp -o ejemplos/ejemplo3
```

## Ejecución

1. Iniciar el servidor (puerto por defecto: 5050):

   ```bash
   ./servidor            # o: ./servidor <puerto>
   ```

2. En otra terminal, ejecutar cualquiera de los clientes de ejemplo:

   ```bash
   ./ejemplos/ejemplo1   # o ejemplo2, ejemplo3
   ```

   Los clientes aceptan opcionalmente host y puerto:

   ```bash
   ./ejemplos/ejemplo1 127.0.0.1 5050
   ```

También se puede interactuar con el servidor usando `netcat`:

```bash
nc 127.0.0.1 5050
INSERTAR 'Mas Por Menos' -84.0907 9.9333
CONSULTAR 'Mas Por Menos'
```

## Corridas de ejemplo

Cada corrida es un archivo `.cpp` independiente en `ejemplos/`, que se compila y
ejecuta por separado. Todas actúan como clientes TCP del servidor.

- **`ejemplo1.cpp`** — `INSERTAR` y `CONSULTAR`: inserta tres negocios y los
  consulta.
- **`ejemplo2.cpp`** — `ACTUALIZAR LAT` y `ACTUALIZAR LON`: incluye valores
  negativos y el caso de actualizar un negocio inexistente.
- **`ejemplo3.cpp`** — `ELIMINAR` y casos límite: elimina un negocio, consulta
  uno ya eliminado, intenta eliminar uno inexistente y prueba comandos mal
  formados.

## Estructura del repositorio

```
.
├── README.md
├── Makefile
├── servidor.cpp          # Implementación del protocolo + base de datos
└── ejemplos/
    ├── ejemplo1.cpp      # INSERTAR y CONSULTAR
    ├── ejemplo2.cpp      # ACTUALIZAR LAT y LON
    └── ejemplo3.cpp      # ELIMINAR y casos límite
```

## Notas de diseño

- Todas las operaciones sobre la base de datos usan sentencias preparadas
  (`sqlite3_prepare_v2` + `bind`), lo que evita inyección de SQL y maneja
  correctamente los nombres con espacios.
- El parseo respeta las comillas simples que delimitan los nombres, de modo que
  un nombre como `'Mas Por Menos'` se trata como un solo valor.
- La longitud y la latitud se validan como números que pueden ser negativos y
  tener parte decimal.
- El servidor procesa los comandos línea por línea, de modo que un cliente puede
  enviar varios comandos en la misma conexión.
