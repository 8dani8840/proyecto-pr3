# Cold Case — Thriller de Investigación 2D

**Enigma Byte Studio** | Programación 3 — Escuela de Ingeniería de Sistemas, Universidad de Los Andes (ULA)

Videojuego 2D de misterio e investigación policial desarrollado en **C++17** con **Godot Engine 4** (mediante **GDExtension** nativo, sin lógica en GDScript) y la librería de estructuras de datos **DeSiGNAR**.

---

## Arquitectura y Estructuras de Datos (DeSiGNAR)

Toda la lógica del juego reside en **C++17** (`GameEngine`) y utiliza exclusivamente estructuras de datos de **DeSiGNAR**:

| Componente | Archivo | Estructura DeSiGNAR | Función en el Juego |
| :--- | :--- | :--- | :--- |
| **Inventario** | `InventarioHash` | `SeparateChainingHashTable` | Búsqueda $O(1)$ promedio de objetos clave recogidos por la detective. |
| **Expediente de Pistas** | `ArbolAVL` | `AvlTree` | Almacenamiento balanceado $O(\log n)$ y recorrido ordenado de pistas. |
| **Bitácora de Acciones** | `PilaEventos` | `DynStack` (LIFO) | Historial cronológico de acciones y decisiones recientes. |
| **Sistema de Alertas** | `ColaAlertas` | `DynQueue` (FIFO) | Despacho ordenado de notificaciones y descubrimientos. |
| **Gestor de Escenas** | `GestorEscenas` | `SeparateChainingHashTable` + `DLList` | Acceso directo a escenas por ID y lista de decisiones condicionadas. |
| **Gestor de Sospechosos** | `GestorSospechosos` | `SeparateChainingHashTable` + `DLList` | Consulta $O(1)$ por ID y recorrido ordenado de los perfiles de sospechosos. |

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

* **`MenuController`** — Controla el menú principal (`MainScene.tscn`) y enlaza los botones *Jugar ahora* e *Info de los sospechosos*.
* **`TypewriterController`** — Controla las pantallas con efecto máquina de escribir (`Comienzo.tscn` y `Sospechosos.tscn`), leyendo los textos directamente desde `GameBridge` y `GestorSospechosos`.
* **`PlayerController`** — Controlador `CharacterBody2D` para la exploración 2D en `Habitacion1.tscn`, colisiones e interacción con zonas `InteractableZone`.
* **`HUDController`** — Conecta los paneles modulares (`InvestigationPanel.tscn`, `InventoryPanel.tscn`, `CluePanel.tscn`) con el inventario hash, el árbol AVL de pistas, los sospechosos, las alertas FIFO y el historial LIFO.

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
git clone --recurse-submodules https://github.com/DanielaBalza/proyecto-pr3.git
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
