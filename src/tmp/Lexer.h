#pragma once

struct Lexer {
	const char* src;
	const char* cur;
	const char* end;
	i32         line;
};

static Ast* ParseStatemnt();
static Ast* ParseBlock();
static Ast* ParseReturn();
static Ast* ParseExpression();
static Ast* ParsePrimary();
