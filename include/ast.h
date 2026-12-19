#pragma once

#include "token.h"

typedef enum { AST_NUM, AST_BINOP } Ast_Kind;

typedef struct Ast Ast;
struct Ast {
	Ast_Kind kind;
	union {
		struct { f64 value; } num;
		struct { Ast *lhs, *rhs; Token_Type op; } binop;
	} as;
};



