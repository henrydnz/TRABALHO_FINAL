
/* A Bison parser, made by GNU Bison 2.4.1.  */

/* Skeleton interface for Bison's Yacc-like parsers in C
   
      Copyright (C) 1984, 1989, 1990, 2000, 2001, 2002, 2003, 2004, 2005, 2006
   Free Software Foundation, Inc.
   
   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.
   
   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */


/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     T_IDENTIFIER = 258,
     T_TYPE = 259,
     T_VAL_INT = 260,
     T_VAL_FLOAT = 261,
     T_VAL_CHAR = 262,
     T_VAL_STRING = 263,
     T_VAL_BOOL = 264,
     T_OP_ATTRIBUTION = 265,
     T_OP_LOGIC = 266,
     T_OP_ADD = 267,
     T_OP_MUL = 268,
     T_OP_POW = 269,
     T_OP_RELATIONAL = 270,
     T_OP_BITWISE = 271,
     T_OP_POINTER = 272,
     T_FUNC = 273,
     T_IF = 274,
     T_ELIF = 275,
     T_ELSE = 276,
     T_WHILE = 277,
     T_FOR = 278,
     T_RETURN = 279,
     T_POINTER = 280,
     T_PRINT = 281,
     T_READ = 282,
     T_INCLUDE = 283,
     T_OPEN_BRACKETS = 284,
     T_CLOSE_BRACKETS = 285,
     T_OPEN_PAREN = 286,
     T_CLOSE_PAREN = 287,
     T_SEMICOLON = 288,
     T_COMMA = 289,
     T_IF_WITHOUT_ELSE = 290,
     UNARY = 291
   };
#endif



#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{

/* Line 1676 of yacc.c  */
#line 26 "C:/Users/rique/programming/academic/2026/compiladores/trabalho final compiladores/src/lexer_parser/parser.y"

    char* str;
    struct ASTNode* ast;
    int inteiro;



/* Line 1676 of yacc.c  */
#line 96 "C:/Users/rique/programming/academic/2026/compiladores/trabalho final compiladores/src/lexer_parser/parser.tab.h"
} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif

extern YYSTYPE yylval;

#if ! defined YYLTYPE && ! defined YYLTYPE_IS_DECLARED
typedef struct YYLTYPE
{
  int first_line;
  int first_column;
  int last_line;
  int last_column;
} YYLTYPE;
# define yyltype YYLTYPE /* obsolescent; will be withdrawn */
# define YYLTYPE_IS_DECLARED 1
# define YYLTYPE_IS_TRIVIAL 1
#endif

extern YYLTYPE yylloc;

