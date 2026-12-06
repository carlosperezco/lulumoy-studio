cmake_minimum_required(VERSION 3.16)
# Versión de Lulumoy Studio (MAYOR.MENOR.PARCHE). Es el único lugar donde se cambia:
# de aquí salen el "Acerca de", "lulumoy --version", el nombre del instalador,
# las propiedades del .exe y la documentación. Ver "Versiones" en el README.
project(lulumoy VERSION 1.1.0 LANGUAGES CXX)

# Identificador de la aplicación (escritorio de Linux, AppStream, Flathub). Da
# nombre al .desktop, a los iconos y al metainfo instalados, y la ventana se
# registra con él para que el escritorio la asocie con su icono.
set(LULUMOY_APP_ID "com.donatellatech.lulumoy")

# ---------------------------------------------------------------------------
# Opciones generales
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

include(GNUInstallDirs)

# Todo (ejecutable y librerías) queda junto en build/bin.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# cvcore: en Windows es una DLL (libcvcore.dll, junto al .exe). En Linux se
# enlaza dentro del ejecutable, como en los paquetes de Debian/Ubuntu, que no
# admiten una librería compartida privada sin versión en /usr/lib.
if(WIN32)
    set(_lulumoy_shared_default ON)
else()
    set(_lulumoy_shared_default OFF)
endif()
option(LULUMOY_SHARED_CORE "cvcore como librería dinámica" ${_lulumoy_shared_default})
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(LULUMOY_SHARED_CORE)
    # El ejecutable busca libcvcore.so en su propia carpeta.
    set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
    set(CMAKE_INSTALL_RPATH "$ORIGIN;$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
endif()

if(MSVC)
    add_compile_options(/utf-8 /W3)
else()
    add_compile_options(-Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# Dependencias: solo OpenCV y GTK 3
# ---------------------------------------------------------------------------
set(LULUMOY_OPENCV_MODULES core imgproc imgcodecs)
find_package(OpenCV REQUIRED COMPONENTS ${LULUMOY_OPENCV_MODULES})
if(OpenCV_VERSION_MAJOR GREATER_EQUAL 5)
    # OpenCV 5 movió los contornos y el cálculo de transformaciones al módulo
    # geometry (ver core/include/cvcore/opencv_geometry.h).
    list(APPEND LULUMOY_OPENCV_MODULES geometry)
    find_package(OpenCV REQUIRED COMPONENTS ${LULUMOY_OPENCV_MODULES})
endif()
message(STATUS "OpenCV ${OpenCV_VERSION}: ${LULUMOY_OPENCV_MODULES}")
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)

# ---------------------------------------------------------------------------
# cvcore: operaciones (OpenCV, sin interfaz gráfica)
#
# Cada .cpp de core/modules es un módulo que se registra solo. Para añadir
# una operación basta con crear un archivo ahí; CMake lo detecta.
# Es una librería dinámica o de objetos (OBJECT), nunca estática (.a): de una
# .a el enlazador descartaría los módulos, porque nadie los llama por nombre.
# ---------------------------------------------------------------------------
file(GLOB CVCORE_MODULES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/core/modules/*.cpp)

if(LULUMOY_SHARED_CORE)
    set(_lulumoy_core_type SHARED)
else()
    set(_lulumoy_core_type OBJECT)
endif()
add_library(cvcore ${_lulumoy_core_type}
    core/src/batch.cpp
    core/src/channels.cpp
    core/src/histogram.cpp
    core/src/image_info.cpp
    core/src/image_io.cpp
    core/src/params.cpp
    core/src/pipeline.cpp
    core/src/registry.cpp
    core/src/vectorize.cpp
    ${CVCORE_MODULES}
)
target_include_directories(cvcore PUBLIC core/include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(cvcore PUBLIC ${OpenCV_LIBS})

# Cabeceras y dependencias de cvcore, para quien solo lo usa (cvgui). El código
# de cvcore se enlaza una sola vez, en el ejecutable y en las pruebas.
add_library(cvcore_api INTERFACE)
target_include_directories(cvcore_api INTERFACE core/include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(cvcore_api INTERFACE ${OpenCV_LIBS})

# ---------------------------------------------------------------------------
# cvgui: interfaz gráfica (GTK 3)
# ---------------------------------------------------------------------------
add_library(cvgui STATIC
    gui/src/app_config.cpp
    gui/src/help.cpp
    gui/src/i18n.cpp
    gui/src/kvfile.cpp
    gui/src/main_window.cpp
    gui/src/param_dialog.cpp
    gui/src/histogram_window.cpp
    gui/src/image_view.cpp
    gui/src/param_editor.cpp
    gui/src/properties_dialog.cpp
    gui/src/vectorize_dialog.cpp
)
# Cabecera con la versión, generada en build/generated.
configure_file(app/version.h.in ${CMAKE_BINARY_DIR}/generated/lulumoy_version.h @ONLY)
target_include_directories(cvgui PUBLIC gui/include ${CMAKE_BINARY_DIR}/generated PRIVATE gui/src)
target_link_libraries(cvgui PUBLIC cvcore_api PRIVATE PkgConfig::GTK3)

# ---------------------------------------------------------------------------
# lulumoy: ejecutable (gestión central)
# ---------------------------------------------------------------------------
add_executable(lulumoy app/main.cpp)
target_link_libraries(lulumoy PRIVATE cvgui cvcore)

# Windows: icono y datos de versión dentro del .exe.
if(WIN32)
    enable_language(RC)
    set(LULUMOY_ICON_FILE "${CMAKE_SOURCE_DIR}/assets/lulumoy.ico")
    configure_file(app/lulumoy.rc.in ${CMAKE_BINARY_DIR}/generated/lulumoy.rc @ONLY)
    target_sources(lulumoy PRIVATE ${CMAKE_BINARY_DIR}/generated/lulumoy.rc)
endif()

# En Windows (MinGW) oculta la consola. Desactívelo para ver la salida de
# "lulumoy --list" y "lulumoy --apply".
option(LULUMOY_HIDE_CONSOLE "Ocultar la consola en Windows" ON)
if(WIN32 AND MINGW AND LULUMOY_HIDE_CONSOLE)
    target_link_options(lulumoy PRIVATE -mwindows)
endif()

# Copia configuración, idiomas, imágenes y ayuda junto al ejecutable
# (findResourceDir() en app/main.cpp los busca ahí o en ../share/lulumoy).
add_custom_command(TARGET lulumoy POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/config $<TARGET_FILE_DIR:lulumoy>/config
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/lang $<TARGET_FILE_DIR:lulumoy>/lang
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:lulumoy>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/help $<TARGET_FILE_DIR:lulumoy>/help
    COMMENT "Copiando recursos (config, lang, assets, help)"
)

# ---------------------------------------------------------------------------
# Pruebas sin pantalla (ctest): núcleo y línea de comandos
# ---------------------------------------------------------------------------
option(LULUMOY_TESTS "Compilar las pruebas" ON)
if(LULUMOY_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---------------------------------------------------------------------------
# Instalación
#   Linux:  bin/lulumoy, share/lulumoy/{config,lang,assets,help},
#           .desktop, iconos, metainfo (AppStream) y página de manual.
#   Windows: la carpeta dist/ (ver más abajo).
# ---------------------------------------------------------------------------
if(WIN32)
    # En Windows se instala tal cual la carpeta dist/ que crea
    # empaquetar_windows.sh: programa, DLL, recursos de GTK y licencias.
    set(LULUMOY_DIST_DIR "${CMAKE_SOURCE_DIR}/dist" CACHE PATH
        "Carpeta creada por empaquetar_windows.sh")
    install(CODE "
        if(NOT EXISTS \"${LULUMOY_DIST_DIR}/bin/lulumoy.exe\")
            message(FATAL_ERROR \"No existe ${LULUMOY_DIST_DIR}/bin/lulumoy.exe. Ejecute primero ./empaquetar_windows.sh\")
        endif()")
    install(DIRECTORY "${LULUMOY_DIST_DIR}/" DESTINATION .)
else()
    install(TARGETS lulumoy RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    if(LULUMOY_SHARED_CORE)
        install(TARGETS cvcore LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
    endif()
    install(DIRECTORY config lang help DESTINATION ${CMAKE_INSTALL_DATADIR}/lulumoy)
    # assets/ sin los archivos de escritorio, que van a sus carpetas estándar.
    install(DIRECTORY assets DESTINATION ${CMAKE_INSTALL_DATADIR}/lulumoy
        PATTERN "*.ico" EXCLUDE
        PATTERN "*.desktop" EXCLUDE
        PATTERN "*.metainfo.xml" EXCLUDE)
    install(FILES assets/${LULUMOY_APP_ID}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES assets/${LULUMOY_APP_ID}.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES assets/lulumoy_icon.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
        RENAME ${LULUMOY_APP_ID}.svg)
    install(FILES assets/lulumoy_icon.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps
        RENAME ${LULUMOY_APP_ID}.png)
    install(FILES doc/lulumoy.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
endif()

# ---------------------------------------------------------------------------
# Instalador de Windows con NSIS: "./empaquetar_windows.sh --instalador"
# (o, con dist/ ya creada: "cd build && cpack -G NSIS")
# ---------------------------------------------------------------------------
if(WIN32)
    configure_file("${CMAKE_SOURCE_DIR}/LICENSE" "${CMAKE_BINARY_DIR}/LICENSE.txt" COPYONLY)

    set(CPACK_GENERATOR "NSIS")
    set(CPACK_PACKAGE_NAME "Lulumoy Studio")
    set(CPACK_PACKAGE_VENDOR "DonatellaTech")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Editor de imágenes modular con GTK y OpenCV")
    set(CPACK_PACKAGE_HOMEPAGE_URL "https://donatellatech.com")
    set(CPACK_PACKAGE_FILE_NAME "LulumoyStudio-${PROJECT_VERSION}-win64")
    set(CPACK_PACKAGE_DIRECTORY "${CMAKE_SOURCE_DIR}/instalador")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_BINARY_DIR}/LICENSE.txt")

    # Carpeta propuesta: C:\Program Files\DonatellaTech\Lulumoy Studio
    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "DonatellaTech\\\\Lulumoy Studio")
    # Clave del registro sin subcarpetas: si no, Windows no muestra el programa
    # en "Aplicaciones instaladas" y no se puede desinstalar desde ahí.
    set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "Lulumoy Studio")
    set(CPACK_NSIS_DISPLAY_NAME "Lulumoy Studio")
    set(CPACK_NSIS_PACKAGE_NAME "Lulumoy Studio")
    set(CPACK_NSIS_BRANDING_TEXT "DonatellaTech")
    set(CPACK_NSIS_URL_INFO_ABOUT "https://donatellatech.com")

    # Acceso directo en el menú Inicio (y, si se marca, en el escritorio),
    # icono en "Aplicaciones instaladas" y opción de abrir el programa al terminar.
    set(CPACK_PACKAGE_EXECUTABLES "lulumoy" "Lulumoy Studio")
    set(CPACK_CREATE_DESKTOP_LINKS "lulumoy")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\lulumoy.exe")
    set(CPACK_NSIS_MUI_FINISHPAGE_RUN "lulumoy.exe")

    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH OFF)
    set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)
    set(CPACK_NSIS_MUI_ICON "${CMAKE_SOURCE_DIR}/assets/lulumoy.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_SOURCE_DIR}/assets/lulumoy.ico")

    include(CPack)
endif()

# ---------------------------------------------------------------------------
# Documentación: "cmake --build build --target docs" (necesita Doxygen)
# ---------------------------------------------------------------------------
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    add_custom_target(docs
        COMMAND ${CMAKE_COMMAND} -E env LULUMOY_VERSION=${PROJECT_VERSION}
                ${DOXYGEN_EXECUTABLE} ${CMAKE_SOURCE_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Generando documentación en docs/html"
        VERBATIM
    )
endif()
