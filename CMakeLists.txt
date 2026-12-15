
cmake_minimum_required(VERSION 3.16)

project(DocSearch)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SQLite3 REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

find_library(STEMMER_LIBRARY NAMES stemmer)

if(NOT STEMMER_LIBRARY)
    message(FATAL_ERROR "libstemmer library not found")
endif()

# Общие файлы поисковой системы.
set(DOCSEARCH_CORE_SOURCES
    src/DocumentLoader.cpp
    src/Tokenizer.cpp
    src/Stemmer.cpp
    src/Indexer.cpp
    src/Database.cpp
    src/SearchEngine.cpp
)

# Консольная версия.
add_executable(DocSearch
    src/main.cpp
    src/Application.cpp
    src/ConsoleUI.cpp
    src/ConsoleEncoding.cpp
    ${DOCSEARCH_CORE_SOURCES}
)

target_include_directories(DocSearch PRIVATE include)

target_link_libraries(DocSearch PRIVATE
    SQLite3::SQLite3
    ${STEMMER_LIBRARY}
)

# Графическая версия.
add_executable(DocSearchGUI
    src/gui_main.cpp
    src/MainWindow.cpp
    src/DocSearchService.cpp
    ${DOCSEARCH_CORE_SOURCES}
)

target_include_directories(DocSearchGUI PRIVATE include)

target_link_libraries(DocSearchGUI PRIVATE
    Qt6::Widgets
    SQLite3::SQLite3
    ${STEMMER_LIBRARY}
)
