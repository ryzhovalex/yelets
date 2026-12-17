#pragma once
#include "base.h"

typedef enum {
	TOK_NUM,
	TOK_ID,
	TOK_LBRACKET,
	TOK_RBRACKET,
	TOK_LPAR,
	TOK_RPAR,
	TOK_QUOTE,
	TOK_DQUOTE,
	TOK_SEMI,
	TOK_REF,
	TOK_TRUE,
	TOK_FALSE,
	TOK_NIL,
	
	// keywords
	TOK_DOG,
	TOK_FN,
	TOK_IF,
	TOK_ELSE,
	TOK_WHILE,
	TOK_FOR,

	// operators
	TOK_PLUS,
	TOK_PLUSEQ,
	TOK_PLUSPLUS,
	TOK_MINUS,
	TOK_MINUSEQ,
	TOK_MINUSMINUS,
	TOK_STAR,
	TOK_STAREQ,
	TOK_SLASH,
	TOK_SLASHEQ,
	TOK_PERCENT,
	TOK_PERCENTEQ,
	TOK_EQ,
	TOK_EQEQ,
	TOK_BANG,
	TOK_BANGEQ,
	TOK_LT,
	TOK_LE,
	TOK_GT,
	TOK_GE,
	TOK_AND,
	TOK_OR,
	TOK_POW,
	TOK_POWQ,
	
	// structural
	TOK_EOF,
	TOK_ERR,
} Tok_Type;

typedef struct {
	Tok_Type type;
	const char *start;
	usize len;
	i32 line;	
} Tok;
