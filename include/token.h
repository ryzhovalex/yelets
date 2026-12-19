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
} Token_Type;

typedef struct {
	Token_Type type;
	const char *start;
	usize len;
	i32 line;	
} Token;

static const char *token_name(Token_Type t) {
	switch (t) {
		
		case TOK_NUM: return "NUM";
		case TOK_ID: return "ID";
		case TOK_LBRACKET: return "LBRACKET";
		case TOK_RBRACKET: return "RBRACKET";
		case TOK_LPAR: return "LPAR";
		case TOK_RPAR: return "RPAR";
		case TOK_QUOTE: return "QUOTE";
		case TOK_DQUOTE: return "DQUOTE";
		case TOK_SEMI: return "SEMI";
		case TOK_REF: return "REF";
		case TOK_TRUE: return "TRUE";
		case TOK_FALSE: return "FALSE";
		case TOK_NIL: return "NIL";
		
		// keywords
		case TOK_DOG: return "DOG";
		case TOK_FN: return "FN";
		case TOK_IF: return "IF";
		case TOK_ELSE: return "ELSE";
		case TOK_WHILE: return "WHILE";
		case TOK_FOR: return "FOR";
	
		// operators
		case TOK_PLUS: return "PLUS";
		case TOK_PLUSEQ: return "PLUSEQ";
		case TOK_PLUSPLUS: return "PLUSPLUS";
		case TOK_MINUS: return "MINUS";
		case TOK_MINUSEQ: return "MINUSEQ";
		case TOK_MINUSMINUS: return "MINUSMINUS";
		case TOK_STAR: return "STAR";
		case TOK_STAREQ: return "STAREQ";
		case TOK_SLASH: return "SLASH";
		case TOK_SLASHEQ: return "SLASHEQ";
		case TOK_PERCENT: return "PERCENT";
		case TOK_PERCENTEQ: return "PERCENTEQ";
		case TOK_EQ: return "EQ";
		case TOK_EQEQ: return "EQEQ";
		case TOK_BANG: return "BANG";
		case TOK_BANGEQ: return "BANGEQ";
		case TOK_LT: return "LT";
		case TOK_LE: return "LE";
		case TOK_GT: return "GT";
		case TOK_GE: return "GE";
		case TOK_AND: return "AND";
		case TOK_OR: return "OR";
		case TOK_POW: return "POWER";
		case TOK_POWQ: return "POWEREQ";
		
		// structural
		case TOK_EOF: return "EOF";
		default: return "ERR";
	}
}
