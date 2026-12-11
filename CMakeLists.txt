cmake_minimum_required(VERSION 3.12)
project(Bomberman_Game C)

# Même standard et mêmes avertissements que sources/src/Makefile et
# tests/Makefile (gnu99 = C99 avec les extensions GNU).
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif ()

# Recherche de la bibliothèque SDL 1.2
find_package(SDL REQUIRED)
include_directories(${SDL_INCLUDE_DIR})

# Recherche de la bibliothèque SDL_image
find_package(SDL_image REQUIRED)
include_directories(${SDL_IMAGE_INCLUDE_DIR})

# Inclusion des headers du projet
include_directories(sources/include)

# Tous les fichiers .c du jeu, sauf main.c : compilés une seule fois, partagés
# par le jeu et par les tests (qui ont leur propre main).
# CONFIGURE_DEPENDS force CMake à revérifier le glob à chaque build, pour
# détecter les fichiers ajoutés, supprimés ou renommés.
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS "sources/src/*.c")
list(REMOVE_ITEM GAME_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/sources/src/main.c")
add_library(bombeirb_core OBJECT ${GAME_SOURCES})

# SDL 1.2, SDL_image et la lib math (m, pour la synthèse audio)
set(GAME_LIBRARIES ${SDL_LIBRARY} ${SDL_IMAGE_LIBRARY} m)

# Le jeu. Il se lance depuis le dossier sources/ (data/, maps/, sprite/).
add_executable(Bomberman_Game sources/src/main.c $<TARGET_OBJECTS:bombeirb_core>)
target_link_libraries(Bomberman_Game ${GAME_LIBRARIES})

# Les tests : `ctest` (ou la cible bombeirb_tests) les lance depuis tests/,
# d'où ils lisent leurs fixtures et le dossier du jeu (../sources).
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "tests/*.c")
add_executable(bombeirb_tests ${TEST_SOURCES} $<TARGET_OBJECTS:bombeirb_core>)
target_link_libraries(bombeirb_tests ${GAME_LIBRARIES})

enable_testing()
add_test(NAME bombeirb_tests COMMAND bombeirb_tests
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests)
