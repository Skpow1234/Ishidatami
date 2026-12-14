# cmake/Dependencies.cmake
# Upstream dependencies, fetched by git tag. Override a tag with
# -DCHAKAI_TAG=... / -DIRODORI_TAG=..., or use a local checkout with
# -DFETCHCONTENT_SOURCE_DIR_CHAKAI=... / -DFETCHCONTENT_SOURCE_DIR_IRODORI=...
#
# Order matters: FetchContent keeps the FIRST declaration of a dependency name.
# Chakai's own cmake/Dependencies.cmake declares Kuchi and Irodori too. Irodori is
# therefore declared and made available BEFORE Chakai, so Ishidatami's IRODORI_TAG
# is the one that wins and Chakai's (identical or not) declaration is ignored. Both
# then link the single Irodori::irodori target. Kuchi is only declared by Chakai
# (Ishidatami never uses it directly), so Chakai's KUCHI_TAG applies.
include(FetchContent)

set(IRODORI_TAG "v0.1.0" CACHE STRING "Irodori git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(irodori
  GIT_REPOSITORY https://github.com/Skpow1234/Irodori.git
  GIT_TAG        ${IRODORI_TAG})
FetchContent_MakeAvailable(irodori) # provides Irodori::irodori

set(CHAKAI_TAG "v0.2.0" CACHE STRING "Chakai git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(chakai
  GIT_REPOSITORY https://github.com/Skpow1234/Chakai.git
  GIT_TAG        ${CHAKAI_TAG})
FetchContent_MakeAvailable(chakai)  # provides Chakai::chakai (and Kuchi::kuchi through it)
