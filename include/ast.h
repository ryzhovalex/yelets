#pragma once

#include "token.h"

typedef enum {
	AST_NUM,
	AST_BINOP,
	AST_ID,
	AST_ASSIGN,
	AST_BLOCK,
	AST_RETURN,
	AST_CALL,
	AST_ECALL,
	AST_FN,
} Ast_Kind;

typedef struct Ast Ast;

typedef struct {
	Ast **items;
	usize count;
} Ast_List;

struct Ast {
	Ast_Kind kind;
	union {
		struct { f64 value; } num;
		struct { Ast *lhs, *rhs; Token_Type op; } binop;
		struct { Ast *callee; Ast_List args; } call;
		struct { const char *name; usize len; } id;
		struct { Ast *target, *value; } assign;		
		struct { Ast_List params; Ast *body; } fn;
		struct { Ast_List stmts; } block;
		struct { Ast *value; } ret;  // use null for bare return
	} as;
};




