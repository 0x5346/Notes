# CMakeList.txt: projekt CMake dla elementu Notes, dołącz źródło i zdefiniuj
# tutaj logikę specyficzną dla projektu.
#

# Dodaj źródło do pliku wykonywalnego tego projektu.
add_executable (Notes WIN32 "Notes.cpp" "Notes.h"    )

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET Notes PROPERTY CXX_STANDARD 20)
endif()

# TODO: Dodaj testy i zainstaluj elementy docelowe w razie potrzeby.
