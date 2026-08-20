cmake_minimum_required(VERSION 3.29)
project(Bomberman_Game C)

set(CMAKE_C_STANDARD 11)

# Recherche de la bibliothèque SDL 1.2
find_package(SDL REQUIRED)
include_directories(${SDL_INCLUDE_DIR})

# Recherche de la bibliothèque SDL_image
find_package(SDL_image REQUIRED)
include_directories(${SDL_IMAGE_INCLUDE_DIR})

# Inclusion des headers de ton projet
include_directories(sources/include)

# Ajouter tous les fichiers .c du dossier sources/src
# CONFIGURE_DEPENDS force CMake a re-verifier le glob a chaque build,
# pour detecter les fichiers ajoutes/supprimes/renommes.
file(GLOB SOURCES CONFIGURE_DEPENDS "sources/src/*.c")

# Ajout des fichiers sources automatiquement trouvés
add_executable(Bomberman_Game ${SOURCES})

# Lien avec SDL 1.2, SDL_image et la lib math (m, pour la synthese audio)
target_link_libraries(Bomberman_Game ${SDL_LIBRARY} ${SDL_IMAGE_LIBRARY} m)
