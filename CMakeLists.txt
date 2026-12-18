cmake_minimum_required(VERSION 3.20)
project(ColdCase VERSION 1.0 LANGUAGES CXX)

# ============================================================
#  Estandar C++17 y codigo independiente de posicion (PIC)
#  PIC es obligatorio en GNU/Linux y macOS al enlazar librerias
#  estaticas (DeSiGNAR, godot-cpp) dentro de una libreria compartida
#  (.so / .dylib) de GDExtension.
# ============================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ============================================================
#  Opciones de compilacion por plataforma
# ============================================================
if(WIN32 AND MINGW)
    # Enlazado estatico en Windows (MinGW) para evitar dependencias externas
    add_link_options(-static-libgcc -static-libstdc++)
elseif(MSVC)
    # Fuerza codificacion UTF-8 en MSVC
    add_compile_options(/utf-8)
endif()

# ============================================================
#  Opciones de compilacion del proyecto
# ============================================================
option(BUILD_GUI   "Compilar version Qt6 (legado)"         OFF)
option(BUILD_TESTS "Compilar ejecutables de prueba"        ON)
option(BUILD_GODOT "Compilar libreria GDExtension Godot"   ON)

# ============================================================
#  Rutas portables de dependencias locales (relativas al proyecto)
#  Se pueden sobrescribir al configurar con:
#    -DDESIGNAR_DIR=ruta/a/DeSiGNAR
#    -DGODOT_CPP_DIR=ruta/a/godot-cpp
# ============================================================
set(DESIGNAR_DIR "third_party/DeSiGNAR" CACHE PATH "Ruta relativa o local a la libreria DeSiGNAR")
set(GODOT_CPP_DIR "third_party/godot-cpp" CACHE PATH "Ruta relativa o local a godot-cpp")

get_filename_component(DESIGNAR_RESOLVED_DIR "${DESIGNAR_DIR}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
get_filename_component(GODOT_CPP_RESOLVED_DIR "${GODOT_CPP_DIR}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")

# ============================================================
#  1. DeSiGNAR - libreria de estructuras de datos
# ============================================================
if(EXISTS "${DESIGNAR_RESOLVED_DIR}/CMakeLists.txt")
    # Desactivamos ejemplos, tests y warnings-as-errors internos de DeSiGNAR
    # para garantizar compilacion limpia en Windows, macOS y GNU/Linux.
    set(DESIGNAR_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
    set(DESIGNAR_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(DESIGNAR_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
    add_subdirectory("${DESIGNAR_RESOLVED_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/third_party/DeSiGNAR")
    set(DESIGNAR_AVAILABLE TRUE)
else()
    message(FATAL_ERROR
        "DeSiGNAR no encontrado en '${DESIGNAR_RESOLVED_DIR}'. "
        "Verifica que exista third_party/DeSiGNAR o indica -DDESIGNAR_DIR=<ruta>.")
endif()

# ============================================================
#  2. godot-cpp - bindings de Godot 4 para C++
# ============================================================
if(BUILD_GODOT AND EXISTS "${GODOT_CPP_RESOLVED_DIR}/CMakeLists.txt")
    set(GODOT_CPP_AVAILABLE TRUE)
    add_subdirectory("${GODOT_CPP_RESOLVED_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/third_party/godot-cpp")
else()
    if(BUILD_GODOT)
        message(WARNING
            "godot-cpp no encontrado en '${GODOT_CPP_RESOLVED_DIR}'. "
            "Se omitira coldcase_gdext. Indica -DGODOT_CPP_DIR=<ruta> si esta en otra carpeta.")
    endif()
    set(GODOT_CPP_AVAILABLE FALSE)
endif()

# ============================================================
#  Fuentes compartidas (estructuras DeSiGNAR + motor)
# ============================================================
set(SOURCES_ESTRUCTURAS
    src/structures/InventarioHash.cpp
    src/structures/ArbolAVL.cpp
    src/structures/PilaEventos.cpp
    src/structures/ColaAlertas.cpp
    src/structures/GestorEscenas.cpp
    src/structures/GestorInteractuables.cpp
    src/structures/GestorSospechosos.cpp
    src/structures/GestorProgresoHabitaciones.cpp
    src/structures/SerializadorProgreso.cpp
    src/structures/GestorPistasVisuales.cpp
    src/structures/EstadoHabitacion1.cpp
    src/structures/TableroTresEnRaya.cpp
    src/structures/GestorCasoRotativo.cpp
    src/structures/GestorPoderes.cpp
    src/structures/PuzzlePiezasFoto.cpp
    src/structures/RompecabezasPalabras.cpp
    src/structures/EstadoHabitacion2.cpp
    src/structures/MapaPasillosHab3.cpp
    src/structures/EstadoHabitacion3.cpp
    src/structures/JuegoMemoria.cpp
    src/structures/MapaHabitacion4.cpp
    src/structures/CandadoTresLlaves.cpp
    src/structures/SecuenciaEspejoTocador.cpp
    src/structures/RestauradorRetrato.cpp
    src/structures/EstadoHabitacion4.cpp
    src/structures/GestorFondosHabitacion.cpp
    src/structures/ControladorParpadeoLinterna.cpp
    src/structures/ValidadorUsoLinterna.cpp
    src/structures/ReconstructorProgresoPrevio.cpp
    src/structures/EstadoHabitacion5.cpp
    src/structures/GestorMusicaAmbiente.cpp
)

set(SOURCES_GAME
    src/game/GameEngine.cpp
)

# ============================================================
#  Target 1: cold_case_consola - Modo consola (con DeSiGNAR)
# ============================================================
add_executable(cold_case_consola
    src/game/main.cpp
    ${SOURCES_ESTRUCTURAS}
    ${SOURCES_GAME}
)
target_include_directories(cold_case_consola PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(cold_case_consola PRIVATE Designar::Designar)
target_compile_definitions(cold_case_consola PRIVATE USE_DESIGNAR=1)

# ============================================================
#  Funcion auxiliar para registrar tests (con DeSiGNAR)
# ============================================================
function(add_test_target name source)
    add_executable(${name}
        ${source}
        ${SOURCES_ESTRUCTURAS}
        ${SOURCES_GAME}
    )
    target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(${name} PRIVATE Designar::Designar)
    target_compile_definitions(${name} PRIVATE USE_DESIGNAR=1)
endfunction()

if(BUILD_TESTS)
    add_test_target(test_inventario  tests/test_inventario.cpp)
    add_test_target(test_avl         tests/test_avl.cpp)
    add_test_target(test_pila_cola   tests/test_pila_cola.cpp)
endif()

# ============================================================
#  Target 2: GDExtension
#  Salida multiplataforma en godot_project/bin/:
#    - Windows   : libcoldcase.dll
#    - macOS     : libcoldcase.dylib
#    - GNU/Linux : libcoldcase.so
# ============================================================
if(GODOT_CPP_AVAILABLE)
    set(GODOT_BIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/godot_project/bin")

    add_library(coldcase_gdext SHARED
        src/gdextension/ColdCaseExtension.cpp
        src/gdextension/GameBridge.cpp
        src/gdextension/InteractableZone.cpp
        src/gdextension/PlayerController.cpp
        src/gdextension/HUDController.cpp
        src/gdextension/MenuController.cpp
        src/gdextension/TypewriterController.cpp
        src/gdextension/MapController.cpp
        src/gdextension/RoomController.cpp
        src/gdextension/SaveManager.cpp
        src/gdextension/SuspectsController.cpp
        src/gdextension/VisorPistasController.cpp
        src/gdextension/MinijuegoTresEnRayaController.cpp
        src/gdextension/Habitacion1Controller.cpp
        src/gdextension/CameraExploracionController.cpp
        src/gdextension/HaloAtmosferaController.cpp
        src/gdextension/MinijuegoPuzzleFotoController.cpp
        src/gdextension/MinijuegoCartaPalabrasController.cpp
        src/gdextension/Habitacion2Controller.cpp
        src/gdextension/SelectorCulpableController.cpp
        src/gdextension/MounstruoPersecutorController.cpp
        src/gdextension/Habitacion3Controller.cpp
        src/gdextension/MinijuegoMemoryController.cpp
        src/gdextension/MinijuegoCandadoController.cpp
        src/gdextension/MinijuegoTocadorController.cpp
        src/gdextension/MinijuegoRetratoController.cpp
        src/gdextension/Habitacion4Controller.cpp
        src/gdextension/Habitacion5Controller.cpp
        src/gdextension/EstilizadorBotonSiguiente.cpp
        src/gdextension/MusicaAmbienteController.cpp
        ${SOURCES_ESTRUCTURAS}
        ${SOURCES_GAME}
    )
    target_include_directories(coldcase_gdext PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/gdextension"
    )
    target_link_libraries(coldcase_gdext PRIVATE godot::cpp Designar::Designar)
    target_compile_definitions(coldcase_gdext PRIVATE USE_DESIGNAR=1)

    if(WIN32 AND MINGW)
        target_link_libraries(coldcase_gdext PRIVATE -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic)
    endif()

    # Nombre y ruta de salida portables para generadores mono y multi-configuracion
    set_target_properties(coldcase_gdext PROPERTIES
        OUTPUT_NAME "libcoldcase"
        PREFIX ""
        RUNTIME_OUTPUT_DIRECTORY "${GODOT_BIN_DIR}"
        LIBRARY_OUTPUT_DIRECTORY "${GODOT_BIN_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${GODOT_BIN_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${GODOT_BIN_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${GODOT_BIN_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${GODOT_BIN_DIR}"
        LIBRARY_OUTPUT_DIRECTORY_DEBUG "${GODOT_BIN_DIR}"
        LIBRARY_OUTPUT_DIRECTORY_RELEASE "${GODOT_BIN_DIR}"
        LIBRARY_OUTPUT_DIRECTORY_RELWITHDEBINFO "${GODOT_BIN_DIR}"
        LIBRARY_OUTPUT_DIRECTORY_MINSIZEREL "${GODOT_BIN_DIR}"
    )

    if(APPLE)
        set_target_properties(coldcase_gdext PROPERTIES
            MACOSX_RPATH ON
            BUILD_RPATH "@loader_path"
            INSTALL_RPATH "@loader_path"
        )
    elseif(UNIX)
        set_target_properties(coldcase_gdext PROPERTIES
            BUILD_RPATH "$ORIGIN"
            INSTALL_RPATH "$ORIGIN"
        )
    endif()
endif()

# ============================================================
#  Target 3: cold_case - GUI con Qt6 (Opcional / Legado)
# ============================================================
if(BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
    if(Qt6_FOUND)
        set(CMAKE_AUTOMOC ON)
        set(CMAKE_AUTOUIC ON)
        set(CMAKE_AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/resources")

        add_executable(cold_case
            src/game/main_qt.cpp
            src/ui/MainWindow.cpp
            ${SOURCES_ESTRUCTURAS}
            ${SOURCES_GAME}
        )
        target_include_directories(cold_case PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/resources"
            "${CMAKE_CURRENT_BINARY_DIR}"
        )
        target_link_libraries(cold_case PRIVATE Qt6::Core Qt6::Widgets Designar::Designar)
        if(WIN32)
            set_target_properties(cold_case PROPERTIES WIN32_EXECUTABLE TRUE)
        endif()
    endif()
endif()

# ============================================================
#  Resumen al configurar
# ============================================================
message(STATUS "")
message(STATUS "=== Cold Case - Configuracion CMake ===")
message(STATUS "  Sistema     : ${CMAKE_SYSTEM_NAME} (${CMAKE_SYSTEM_PROCESSOR})")
message(STATUS "  Compilador  : ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "  Estandar    : C++${CMAKE_CXX_STANDARD}")
message(STATUS "  DeSiGNAR    : ${DESIGNAR_AVAILABLE} (${DESIGNAR_RESOLVED_DIR})")
message(STATUS "  godot-cpp   : ${GODOT_CPP_AVAILABLE} (${GODOT_CPP_RESOLVED_DIR})")
message(STATUS "  Tests       : ${BUILD_TESTS}")
message(STATUS "  GUI Qt6     : ${BUILD_GUI}")
message(STATUS "")
