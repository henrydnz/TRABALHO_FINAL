cmake_minimum_required(VERSION 4.4)
project(TRABALHO_FINAL C)

set(CMAKE_C_STANDARD 17)

find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

# build/parser.tab.c && build/parser.tab.h
BISON_TARGET(Parser
    ${CMAKE_CURRENT_SOURCE_DIR}/src/lexer_parser/parser.y
    ${CMAKE_CURRENT_SOURCE_DIR}/src/lexer_parser/parser.tab.c
    DEFINES_FILE ${CMAKE_CURRENT_SOURCE_DIR}/src/lexer_parser/parser.tab.h
)

# build/lex.yy.c
FLEX_TARGET(Scanner
    ${CMAKE_CURRENT_SOURCE_DIR}/src/lexer_parser/lexer.l
    ${CMAKE_CURRENT_SOURCE_DIR}/src/lexer_parser/lex.yy.c
)

ADD_FLEX_BISON_DEPENDENCY(Scanner Parser)

add_executable(compiler
    ${BISON_Parser_OUTPUTS}
    ${FLEX_Scanner_OUTPUTS}
        src/compiler.h
        src/ast.c
        src/erros.c
        src/tipos.c
        src/lexico.c
        src/semantica.c
        src/simbolos.c
        src/main.c
)

target_include_directories(compiler PRIVATE src src/lexer_parser)
