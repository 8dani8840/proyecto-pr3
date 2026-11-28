# Documento Técnico — Cold Case

**Equipo:** Enigma Byte Studio  
**Asignatura:** Programación 3 — Escuela de Ingeniería de Sistemas (ULA)  
**Lenguaje y Estándar:** C++17  
**Motor Gráfico:** Godot Engine 4 (vía GDExtension / `godot-cpp`, sin lógica en GDScript)  
**Librería de Estructuras de Datos:** `DeSiGNAR` (`third_party/DeSiGNAR`)  
**Metodología de Gestión:** Kanban + GitFlow  

---

## 1. Arquitectura General del Sistema

**Cold Case** es un videojuego 2D de misterio e investigación policial diseñado bajo una separación estricta entre **lógica de negocio/estructuras de datos (C++17)** y **capa de presentación (Godot 4)**:

* **Núcleo Lógico (`include/` y `src/`):** Implementa el motor del juego (`GameEngine`) y las estructuras de datos respaldadas por `DeSiGNAR` (`InventarioHash`, `ArbolAVL`, `PilaEventos`, `ColaAlertas`, `GestorEscenas` y `GestorSospechosos`). Puede compilarse de forma independiente como ejecutable de demostración en consola (`cold_case_consola`) o como biblioteca dinámica compartida (`libcoldcase.dll` / `libcoldcase.so`).
* **Puente y Controladores Nativos GDExtension (`src/gdextension/`):** Expone `GameBridge`, `InteractableZone` y los controladores 2D en C++ (`MenuController`, `TypewriterController`, `PlayerController`, `HUDController`) mediante `ColdCaseExtension`, permitiendo gestionar navegación, narración, movimiento 2D y HUD directamente desde C++17 sin escribir lógica de juego en GDScript.
* **Interfaz Gráfica 2D (`godot_project/`):** Contiene la configuración del proyecto (`project.godot`), el manifiesto nativo (`cold_case.gdextension`) y las escenas 2D en `godot_project/scenes/`:
  * `MainScene.tscn` — Menú principal controlado por `MenuController`.
  * `Comienzo.tscn` — Pantalla de introducción narrativa controlada por `TypewriterController`.
  * `Sospechosos.tscn` — Pantalla de perfiles de sospechosos alimentada por `GestorSospechosos` y `TypewriterController`.
  * `Habitacion1.tscn` — Escena jugable 2D con exploración del personaje (`PlayerController`), zonas interactuables (`InteractableZone`) y HUD en tiempo real (`HUDController`).
  * `InvestigationPanel.tscn`, `InventoryPanel.tscn`, `CluePanel.tscn` — Paneles modulares de investigación, inventario y expediente de pistas.

---

## 2. Estado de Implementación por Módulo

Para garantizar transparencia técnica durante la evaluación, se distingue explícitamente entre componentes funcionales verificados y extensiones futuras:

| Módulo / Característica | Estado | Descripción Técnica |
| :--- | :--- | :--- |
| **Motor Central (`GameEngine`)** | **[IMPLEMENTADO]** | Orquesta narrativa, inventario, expediente de pistas, perfiles de sospechosos, historial de acciones y cola de alertas en C++17. |
| **Inventario (`InventarioHash`)** | **[IMPLEMENTADO]** | Tabla Hash abierta con encadenamiento separado (`Designar::SeparateChainingHashTable`) y función `super_fast_hash` para búsqueda $O(1)$ promedio. |
| **Expediente de Pistas (`ArbolAVL`)** | **[IMPLEMENTADO]** | Árbol binario de búsqueda autobalanceado (`Designar::AvlTree`) ordenado por ID de pista para inserción, búsqueda y recorrido inorden $O(\log n)$. |
| **Historial de Acciones (`PilaEventos`)** | **[IMPLEMENTADO]** | Pila LIFO (`Designar::DynStack`) que registra cronológicamente las acciones de la investigadora. |
| **Cola de Alertas (`ColaAlertas`)** | **[IMPLEMENTADO]** | Cola FIFO (`Designar::DynQueue`) para despachar notificaciones y descubrimientos en orden de llegada. |
| **Gestor de Escenas (`GestorEscenas`)** | **[IMPLEMENTADO]** | Tabla Hash (`Designar::SeparateChainingHashTable`) indexada por ID de escena con lista doblemente enlazada (`Designar::DLList`) de decisiones condicionadas por objetos. |
| **Gestor de Sospechosos (`GestorSospechosos`)** | **[IMPLEMENTADO]** | Tabla Hash (`Designar::SeparateChainingHashTable`) con `super_fast_hash` para consulta $O(1)$ por ID combinada con `Designar::DLList` para mantener el orden de presentación de los perfiles. |
| **Puente GDExtension (`GameBridge`)** | **[IMPLEMENTADO]** | Clase nativa registrada en `ClassDB` de Godot 4 y compilada en `godot_project/bin/libcoldcase.dll`. |
| **Controladores Nativos 2D en C++** | **[IMPLEMENTADO]** | `MenuController`, `TypewriterController`, `PlayerController` y `HUDController` (junto a `InteractableZone`) compilados en C++17 sin GDScript. |
| **Escenas 2D en Godot 4 (`godot_project/scenes/`)** | **[IMPLEMENTADO]** | Flujo completo con `MainScene.tscn`, `Comienzo.tscn`, `Sospechosos.tscn`, `Habitacion1.tscn` y paneles UI (`InvestigationPanel.tscn`, `InventoryPanel.tscn`, `CluePanel.tscn`). |
| **Pruebas Unitarias Automatizadas** | **[IMPLEMENTADO]** | Suites `test_inventario`, `test_avl` y `test_pila_cola` (60 aserciones aprobadas, 0 fallos) más demo integral `cold_case_consola`. |
| **Arte 2D Adicional y Audio Ambiental** | **[PLANIFICADO]** | Incorporación de más fondos ilustrados de la mansión Blackwood, animaciones adicionales y efectos sonoros en Godot 4. |
| **Guardado/Carga Persistente en Disco** | **[PLANIFICADO]** | Serialización del estado de `GameEngine` a archivo externo para continuar partidas entre sesiones. |
| **Capítulos Adicionales del Caso** | **[PLANIFICADO]** | Expansión de escenas y pistas más allá del caso piloto *La Mansión Blackwood*. |

---

## 3. Estructuras de Datos con `DeSiGNAR`

Todas las estructuras de datos del proyecto están respaldadas por la librería `DeSiGNAR` (integrada como submódulo Git en `third_party/DeSiGNAR` y enlazada estáticamente mediante CMake):

1. **Tabla Hash (`InventarioHash` y `GestorEscenas`):**
   * **Clase `DeSiGNAR`:** `Designar::SeparateChainingHashTable<Key, Cmp>` junto con `Designar::super_fast_hash` (`<chainedhash.hpp>`, `<hash.hpp>`).
   * **Uso en el juego:** En `InventarioHash` permite verificar en tiempo constante $O(1)$ si Sofía Ramos posee un objeto clave (como `llave_b` o `grabacion_eleanor`) antes de habilitar una acción. En `GestorEscenas` almacena los registros de cada escena indexados por su `id`, acompañados de una lista doblemente enlazada `Designar::DLList<AristaDecision>` (`<list.hpp>`) con las opciones disponibles desde esa ubicación.
2. **Gestor de Sospechosos (`GestorSospechosos`):**
   * **Clases `DeSiGNAR`:** `Designar::SeparateChainingHashTable<Sospechoso, CmpSospechoso>` con `Designar::super_fast_hash` (`<chainedhash.hpp>`, `<hash.hpp>`) y `Designar::DLList<Sospechoso>` (`<list.hpp>`).
   * **Uso en el juego:** Administra los perfiles narrativos de los sospechosos del caso permitiendo búsqueda directa en $O(1)$ promedio por `id` (`buscar`) y recorrido en orden de registro (`obtenerTodos`, `obtenerTextoPerfiles`) para las pantallas `Sospechosos.tscn` y el panel de sospechosos del `HUDController`.
3. **Árbol AVL (`ArbolAVL`):**
   * **Clase `DeSiGNAR`:** `Designar::AvlTree<Pista, CmpPista>` (`<avltree.hpp>`).
   * **Uso en el juego:** Mantiene el expediente de pistas siempre ordenado ascendentemente por identificador único sin degradarse ante inserciones secuenciales, permitiendo recorridos ordenados inorden y filtrado por categoría (`Documental`, `Fisica`, `Testimonial`, `Digital`).
4. **Pila LIFO (`PilaEventos`):**
   * **Clase `DeSiGNAR`:** `Designar::DynStack<Evento>` (`<stack.hpp>`).
   * **Uso en el juego:** Registra la bitácora de eventos y decisiones tomadas por la jugadora, permitiendo consultar los últimos $N$ movimientos realizados desde el tope de la pila.
5. **Cola FIFO (`ColaAlertas`):**
   * **Clase `DeSiGNAR`:** `Designar::DynQueue<Evento>` (`<queue.hpp>`).
   * **Uso en el juego:** Gestiona la cola de mensajes y descubrimientos pendientes para mostrarlos al jugador estrictamente en el orden en que ocurrieron.

---

## 4. Integración con Godot 4 (GDExtension)

Para cumplir la restricción de **cero lógica en GDScript**, se construyó una extensión nativa en C++17:

* **`ColdCaseExtension.cpp`:** Registra el módulo ante `GDExtensionInterfaceGetProcAddress` en `MODULE_INITIALIZATION_LEVEL_SCENE` y da de alta en `ClassDB` las clases nativas: `GameBridge`, `InteractableZone`, `PlayerController`, `HUDController`, `MenuController` y `TypewriterController`.
* **`GameBridge.hpp` / `GameBridge.cpp`:** Encapsula `GameEngine` y expone métodos y señales enlazados con `ClassDB::bind_method` para consultar escenas, decisiones, inventario, pistas, sospechosos, alertas e historial.
* **Controladores Nativos 2D (`src/gdextension/`):**
  * **`MenuController` (`godot::Control`):** Gestiona el menú principal (`MainScene.tscn`), enlazando los botones *Jugar ahora* e *Info de los sospechosos* hacia `Comienzo.tscn` y `Sospechosos.tscn`.
  * **`TypewriterController` (`godot::Control`):** Implementa el efecto máquina de escribir con velocidad configurable y avance automático/manual para las pantallas `Comienzo.tscn` (`content_mode = "intro"`) y `Sospechosos.tscn` (`content_mode = "suspects"`), obteniendo el texto directamente desde `GameBridge`.
  * **`PlayerController` (`godot::CharacterBody2D`):** Controla el desplazamiento 2D de la detective en `Habitacion1.tscn`, colisiones, detección de la zona `InteractableZone` más cercana y disparo de interacciones hacia `GameBridge`.
  * **`HUDController` (`godot::Control`):** Sincroniza la interfaz en partida (`InvestigationPanel.tscn`, `InventoryPanel.tscn`, `CluePanel.tscn`, alertas, historial y panel de sospechosos) con las señales de `GameBridge` y soporta filtrado de pistas por categoría.
* **Configuración (`godot_project/cold_case.gdextension`):** Vincula la biblioteca compilada (`res://bin/libcoldcase.dll` en Windows 64-bit y `res://bin/libcoldcase.so` en Linux 64-bit) con `entry_symbol = "coldcase_library_init"`.

---

## 5. Metodología de Desarrollo: Kanban + GitFlow

El desarrollo se organizó combinando un **tablero Kanban** de flujo continuo con el modelo de ramificación **GitFlow**:

### 5.1 Flujo del Tablero Kanban
El ciclo de vida de cada tarea se gestionó a través de cinco columnas explícitas:

1. **Notes:** Ideas de diseño narrativo, requisitos de evaluación y arquitectura GDExtension.
2. **To-Do:** Tareas priorizadas y listas para ejecución (migración de estructuras, configuración de CMake, montaje de escenas 2D, controladores nativos y redacción técnica).
3. **InProgress:** Tareas en desarrollo activo sobre una rama `feature/*` aislada.
4. **Testing:** Validación mediante compilación cruzada CMake, ejecución de suites unitarias (`test_inventario`, `test_avl`, `test_pila_cola`) y verificación de carga de `libcoldcase.dll` y escenas en Godot 4.
5. **Done:** Tareas aprobadas e integradas mediante merge `--no-ff` hacia `develop`.

### 5.2 Trazabilidad entre Kanban y Ramas GitFlow

| Rama GitFlow | Propósito Técnico | Estado Kanban |
| :--- | :--- | :--- |
| `main` | Versión estable de entrega del proyecto. | **Done** |
| `develop` | Rama principal de integración continua donde convergen todas las funcionalidades probadas. | **Done** |
| `feature/cmake-designar-godot` | Configuración unificada de `CMakeLists.txt` y registro de submódulos `DeSiGNAR` y `godot-cpp`. | **Done** |
| `feature/designar-migration` | Sustitución de estructuras manuales por contenedores oficiales de `DeSiGNAR` (`SeparateChainingHashTable`, `AvlTree`, `DynStack`, `DynQueue`). | **Done** |
| `feature/godot-scenes` | Creación de `GameBridge` (GDExtension), controladores nativos 2D (`MenuController`, `TypewriterController`, `PlayerController`, `HUDController`), `GestorSospechosos`, escenas en `godot_project/scenes/` y `GestorEscenas`. | **Done** |
| `feature/technical-doc` | Elaboración y actualización de `docs/documento_tecnico.md` con estado de módulos, arquitectura y trazabilidad Kanban. | **Done** |
| `feature/readme-final` | Actualización de `README.md` con guía de clonación, compilación, controladores 2D y estructura del repositorio. | **Done** |
