# Cold Case — Thriller de Investigación 2D

**Enigma Byte Studio** | Programación 3 — Escuela de Ingeniería de Sistemas, Universidad de Los Andes (ULA)

Videojuego 2D de misterio e investigación policial desarrollado en **C++17** con **Godot Engine 4** (mediante **GDExtension** nativo, sin lógica en GDScript) y la librería de estructuras de datos **DeSiGNAR**.

La investigadora **Elara** reabre el caso de la muerte de Eleanor Blackwood enfrentándose a tres sospechosos rotativos: **Kael**, **Alice** y **Damián**.

---

## Arquitectura y Estructuras de Datos (DeSiGNAR)

Toda la lógica del juego reside en **C++17** (`GameEngine`) y utiliza exclusivamente estructuras de datos de **DeSiGNAR**:

| Componente | Archivo | Estructura DeSiGNAR | Función en el Juego |
| :--- | :--- | :--- | :--- |
| **Inventario** | `InventarioHash` | `SeparateChainingHashTable` | Búsqueda $O(1)$ promedio de objetos clave recogidos por **Elara** (`linterna`, `aviso`, etc.). |
| **Expediente de Pistas** | `ArbolAVL` / `GestorPistasVisuales` | `AVLTree` | Almacenamiento balanceado $O(\log n)$ y recorrido ordenado de pistas visuales y documentales. |
| **Bitácora y Estrellas** | `PilaEventos` / `EstadoHabitacion3` | `DynStack` (LIFO) | Historial de acciones y control de las 2 estrellas de `oportunidad` en `habitacion3`. |
| **Alertas, Rotación y BFS** | `ColaAlertas` / `GestorCasoRotativo` / `MapaPasillosHab3` | `DynQueue` (FIFO) | Alertas en orden, rotación de culpables (**Damián / Kael / Alice**) y navegación BFS de `mounstruo`. |
| **Gestor de Escenas** | `GestorEscenas` | `SeparateChainingHashTable` + `DLList` | Acceso directo a escenas por ID y lista de decisiones condicionadas. |
| **Gestor de Sospechosos** | `GestorSospechosos` | `SeparateChainingHashTable` + `DLList` + `DynArray` | Consulta $O(1)$ por ID (`kael`, `alice`, `damian`) y perfiles ordenados. |

---

## Estructura del Repositorio

* `CMakeLists.txt` — Configuración unificada (consola, pruebas unitarias y librería GDExtension).
* `docs/documento_tecnico.md` — Arquitectura, estado de módulos y trazabilidad Kanban + GitFlow.
* `godot_project/` — Proyecto de Godot 4 (`project.godot`, `cold_case.gdextension`, `bin/libcoldcase.dll` y escenas 2D en `scenes/`).
* `include/` y `src/` — Núcleo lógico (`GameEngine`), estructuras con DeSiGNAR (`GestorSospechosos`, `GestorEscenas`, `InventarioHash`, `ArbolAVL`, `PilaEventos`, `ColaAlertas`), puente (`GameBridge`) y controladores nativos 2D (`MenuController`, `TypewriterController`, `PlayerController`, `HUDController`).
* `tests/` — Pruebas unitarias (`test_inventario`, `test_avl`, `test_pila_cola`).
* `third_party/` — Submódulos `DeSiGNAR` y `godot-cpp`.

---

## Controladores 2D en C++ y Escenas (`godot_project/scenes/`)

Toda la interacción visual en Godot 4 se ejecuta mediante clases nativas en C++17 registradas en `ColdCaseExtension` (sin GDScript):

* **`MenuController` y `SelectorCulpableController`** — Controlan el menú principal (`MainScene.tscn`), navegación y selección/rotación de culpable (**Kael**, **Alice** o **Damián**).
* **`TypewriterController` y `SuspectsController`** — Controlan la introducción de la investigadora **Elara** (`Comienzo.tscn`) y las fichas de los sospechosos (`Sospechosos.tscn`).
* **`PlayerController` y `HaloAtmosferaController`** — Desplazamiento 2D de **Elara**, colisiones en pasillos, halo luminoso LED rosa/morado claro y aro de luz de `mounstruo`.
* **`Habitacion1Controller`, `Habitacion2Controller` y `Habitacion3Controller` (+ `MounstruoPersecutorController`)** — Orquestan los minijuegos, pistas por culpable (`sobre`/`foto`, `pergamino`/`carta`, `envoltorio`/`Frase`, `pergamino`/`herencia`, `notita`, `reloj`, `instantanea`, `Guante`), persecución con pausa automática y avance con **`Siguiente habitación`**.
* **`HUDController` y `VisorPistasController`** — Conectan Inventario (incluyendo **`Usar linterna`** y `aviso`), el panel de **Pistas** (`AVLTree`), sospechosos, alertas FIFO e historial LIFO.

---

## Prerrequisitos

* **Git** (con soporte para submódulos).
* **CMake** (3.16 o superior).
* **Compilador C++17:** MinGW-w64 (`g++`) en Windows o `g++` / `clang++` en Linux.
* **Godot Engine 4** (versión estándar 4.x con soporte GDExtension).

---

## Clonación y Compilación

### 1. Clonar el repositorio con submódulos

```bash
git clone --recurse-submodules https://github.com/8dani8840/proyecto-pr3.git
cd proyecto-pr3
```

*(Si ya clonaste el repositorio sin submódulos, ejecuta antes de compilar:)*

```bash
git submodule update --init --recursive
```

### 2. Compilar el proyecto

**En Windows (PowerShell / CMD con MinGW):**

```bash
cmake -S . -B build -G "MinGW Makefiles" -DBUILD_TESTS=ON -DBUILD_GODOT=ON
cmake --build build --parallel
```

**En Linux (GCC + CMake):**

```bash
cmake -S . -B build -DBUILD_TESTS=ON -DBUILD_GODOT=ON
cmake --build build --parallel
```

Esto genera:
* `build/cold_case_consola` (versión demostración en consola).
* `build/test_inventario`, `build/test_avl` y `build/test_pila_cola` (pruebas unitarias).
* `godot_project/bin/libcoldcase.dll` (o `libcoldcase.so` en Linux), lista para abrir `godot_project/project.godot` en Godot 4 y ejecutar con **F5**.

---

## Metodología de Trabajo

El proyecto se desarrolló aplicando **Kanban** (`Notes`, `To-Do`, `InProgress`, `Testing`, `Done`) sincronizado con **GitFlow** (`main`, `develop` y ramas `feature/*`). Ver detalles completos en [`docs/documento_tecnico.md`](docs/documento_tecnico.md).
