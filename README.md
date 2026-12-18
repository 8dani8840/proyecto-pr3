# Cold Case - Thriller de Investigacion 2D

**Enigma Byte Studio** | Programacion 3 - Escuela de Ingenieria de Sistemas, Universidad de Los Andes (ULA)

Videojuego 2D de misterio e investigacion policial desarrollado en **C++17** con **Godot Engine 4.7** (mediante **GDExtension** nativo, sin logica en GDScript) y la libreria de estructuras de datos **DeSiGNAR**.

La investigadora **Elara** reabre el caso de la muerte de **Eleanor Blackwood**, enfrentandose a tres sospechosos con culpable sorpresa rotativo sin orden fijo: **Damian**, **Alice** y **Kael**.

---

## Arquitectura y Estructuras de Datos (DeSiGNAR)

Toda la logica del juego vive en **C++17** (`include/` y `src/`) usando exclusivamente estructuras de **DeSiGNAR** (cero `std::vector`, `std::map`, `std::set` o GDScript):

| Componente | Modulo | Estructuras DeSiGNAR | Funcion en el juego |
| :--- | :--- | :--- | :--- |
| **Inventario** | `InventarioHash` | `SeparateChainingHashTable` | Acceso O(1) a objetos clave (`linterna`, `aviso`, `llave`, `oportunidad`). |
| **Pistas visuales y expediente** | `ArbolAVL` / `GestorPistasVisuales` | `AVLTree` + `DynArray` | Almacenamiento autobalanceado O(log n) y listado ordenado de pistas. |
| **Culpable sorpresa rotativo** | `GestorCasoRotativo` | `DynQueue` + `DynArray` + `AVLTree` | Barajado pseudoaleatorio sin orden fijo ni repeticiones consecutivas. |
| **Habitaciones 1 a 5** | `EstadoHabitacion1..5`, `MapaPasillosHab3`, `MapaHabitacion4` | `AVLTree`, `SeparateChainingHashTable`, `DLList`, `DynQueue`, `DynStack`, `DynArray` | Reglas por culpable, colisiones, pistas ocultas, IA BFS del monstruo y acusacion final. |
| **Minijuegos** | `TableroTresEnRaya`, `PuzzlePiezasFoto`, `RompecabezasPalabras`, `JuegoMemoria`, `CandadoTresLlaves`, `SecuenciaEspejoTocador`, `RestauradorRetrato` | `DynArray`, `DynQueue`, `DynStack`, `AVLTree`, `SeparateChainingHashTable`, `DLList` | Tres en raya por puntos (2000 pts), puzzle de piezas, carta/palabras, memoria contra IA, candado, espejo del tocador y restauracion de retrato con controles deslizantes. |
| **Validacion de linterna** | `ValidadorUsoLinterna` | `AVLTree` + `DynQueue` | Valida que `detective_con_linterna` solo se active en `habitacion3` tras hallar `aviso`. |

---

## Estructura del Repositorio

* `CMakeLists.txt` - Compilacion multiplataforma (Windows, GNU/Linux y macOS) para `coldcase_gdext`, `cold_case_consola` y pruebas unitarias.
* `compilar.bat` / `compilar.sh` - Scripts portables para compilar la GDExtension hacia `godot_project/bin/`.
* `Jugar.bat` / `jugar.sh` - Lanzadores portables que verifican la libreria compilada, ejecutan la importacion inicial en clones limpios y abren Godot 4.
* `godot_project/` - Proyecto de Godot (`project.godot`, `cold_case.gdextension`, escenas en `scenes/`, recursos en `assets/` y salida nativa en `bin/`).
* `include/` y `src/` - Logica C++17 con DeSiGNAR y controladores nativos GDExtension.
* `tests/` - Pruebas unitarias (`test_avl`, `test_inventario`, `test_pila_cola`).
* `third_party/` - Submodulos `DeSiGNAR` y `godot-cpp` declarados en `.gitmodules`.
* `.github/workflows/build.yml` - Integracion continua multiplataforma (Linux, macOS y Windows).

---

## Prerrequisitos

* **Git** (con soporte de submodulos).
* **CMake** 3.20 o superior.
* **Compilador C++17:** MinGW-w64 (`g++`) o MSVC en Windows, `g++`/`clang++` en GNU/Linux, Xcode Command Line Tools (`clang++`) en macOS.
* **Godot Engine 4.7.x** (binario estandar con soporte GDExtension).

---

## Clonado, Compilacion y Ejecucion

### 1. Clonar el repositorio con submodulos

```bash
git clone --recurse-submodules https://github.com/8dani8840/proyecto-pr3.git
cd proyecto-pr3
```

Si ya clonaste el repositorio sin `--recurse-submodules`, descarga las dependencias locales antes de compilar:

```bash
git submodule update --init --recursive
```

### 2. Compilar la GDExtension (una sola vez o al cambiar codigo C++)

* **Windows (CMD / PowerShell):**

```bat
compilar.bat
```

Genera `godot_project/bin/libcoldcase.dll`.

* **GNU/Linux (incluido WSL) y macOS:**

```bash
chmod +x compilar.sh jugar.sh
./compilar.sh
```

Genera `godot_project/bin/libcoldcase.so` en GNU/Linux o `godot_project/bin/libcoldcase.dylib` en macOS.

### 3. Importacion inicial en clones limpios (automatica en los lanzadores)

En un clon limpio la carpeta `godot_project/.godot/` no existe todavia. Antes de lanzar el juego, Godot debe generar `.godot/extension_list.cfg` y los recursos importados `.ctex` para que `MenuController`, `GameBridge`, `MusicaAmbienteController` y el resto de nodos C++ carguen sin quedar como placeholders.

Tanto `./jugar.sh` como `Jugar.bat` detectan automaticamente un clon limpio y ejecutan:

```bash
godot --headless --import --path godot_project
```

Si prefieres hacerlo manualmente antes de abrir el juego, ejecuta ese mismo comando (o abre una vez `godot_project/project.godot` en el editor de Godot).

### 4. Ejecutar el juego

* **Windows:**

```bat
Jugar.bat
```

O indicando la ruta exacta del ejecutable de Godot:

```bat
set GODOT_BIN=C:\ruta\a\Godot_v4.7.2-stable_win64.exe
Jugar.bat
```

* **GNU/Linux (incluido WSL) y macOS:**

```bash
./jugar.sh
```

O indicando el binario mediante `GODOT_BIN`:

```bash
GODOT_BIN=/ruta/a/Godot_v4.7.2-stable_linux.x86_64 ./jugar.sh
```

> **Nota sobre audio en Linux/WSL:** si en un entorno Linux o WSL sin servidor de audio activo Godot muestra el aviso `dummy driver`, el proyecto igual compila y ejecuta con normalidad, unicamente sin salida de sonido.

### 5. Ejecutar pruebas unitarias (opcional)

```bash
cmake --build build --target test_avl test_inventario test_pila_cola --parallel 4
./build/test_avl
./build/test_inventario
./build/test_pila_cola
```
