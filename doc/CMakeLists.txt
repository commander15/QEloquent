find_package(Doxygen)
if (NOT Doxygen_FOUND)
    return()
endif()

# Inputs
file(GLOB MARKDOWNS *.md)
set(SOURCES_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/src/core
    ${PROJECT_SOURCE_DIR}/src/migration
    ${PROJECT_SOURCE_DIR}/src/orm
    ${PROJECT_SOURCE_DIR}/src/query
    ${PROJECT_SOURCE_DIR}/src/seeding
    ${PROJECT_SOURCE_DIR}/src/serialization
    ${PROJECT_SOURCE_DIR}/src/utils
)

macro(doxy option)
    set(DOXYGEN_${option} ${ARGN})
endmacro()

doxy(FILE_PATTERNS *.h *.cpp *.md *.dox)

# Markdown
doxy(USE_MDFILE_AS_MAINPAGE ../README.md)

# Layout and Style
doxy(GENERATE_HTML         YES)
doxy(GENERATE_LATEX        NO)

# Extraction
doxy(EXTRACT_ALL           NO)
doxy(EXTRACT_PACKAGE       YES)
doxy(EXTRACT_STATIC        YES)
doxy(EXTRACT_LOCAL_CLASSES NO)
doxy(EXTRACT_LOCAL_METHODS NO)

# Features
doxy(GENERATE_TREEVIEW  YES)
doxy(MARKDOWN_SUPPORT   YES)
doxy(AUTOLINK_SUPPORT   YES)
doxy(HIDE_UNDOC_MEMBERS YES)
doxy(HIDE_UNDOC_CLASSES YES)
doxy(SORT_MEMBER_DOCS   NO)

# Diagrams
doxy(COLLABORATION_GRAPH NO)

doxygen_add_docs(doc ../README.md ${MARKDOWNS} ${SOURCES_DIRS} ALL)