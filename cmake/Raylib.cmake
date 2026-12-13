include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
# EXCLUDE_FROM_ALL also drops raylib's own install rules (lib, headers, pkg-config), so `cmake --install` and the
# CPack ZIP contain only the game; the raylib target is still built because oop_game links it.
FetchContent_Declare(raylib
  URL      https://github.com/raysan5/raylib/archive/refs/tags/6.2.tar.gz
  URL_HASH SHA256=df7a13129b1bec9e73a6962efff170beba310ee6eab8f94cd000b7316b4db5ee
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  EXCLUDE_FROM_ALL
  SYSTEM)
FetchContent_MakeAvailable(raylib)   # offline: -DFETCHCONTENT_SOURCE_DIR_RAYLIB=<path to raylib-6.2>
# The opaque battle-backdrop plates (assets/art/backdrops/*_far.jpg) are JPEG; raylib's config.h leaves it off.
target_compile_definitions(raylib PRIVATE SUPPORT_FILEFORMAT_JPG=1)
