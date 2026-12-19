#define ARENA_IMPLEMENTATION
#include <stdio.h>
#include <stdlib.h>
#include "base.h"
#include "token.h"
#include "arena.h"
#include "ast.h"

typedef struct {
	const char *src;
	const char *cur;
	const char *end;
	i32        line;
} Lexer;
static Lexer lexer;
static Token cur;

char *read_file(const char *path, usize *out_len) {
	FILE *f = fopen(path, "rb");
	if (!f) {
		return nil;
	}

	if (fseek(f, 0, SEEK_END) != 0) {
		fclose(f);
		return nil;
	}

	long n = ftell(f);
	if (n < 0) {
		fclose(f);
		return nil;
	}
	rewind(f);

	char *buf = malloc((usize)n + 1);
	if (!buf) {
		fclose(f);
		return nil;
	}

	usize got = fread(buf, 1, (usize)n, f);
	if (got != (usize)n) {
		free(buf);
		fclose(f);
		return nil;
	}

	buf[n] = '\0';
	fclose(f);
	*out_len = (usize)n;
	return buf;
}

char lexer_advance() {
	char c = *lexer.cur++;
	if (c == '\n') lexer.line++;
	return c;
}

Token make_token(Token_Type t, const char *start) {
	return (Token){
		t, start, (usize)(lexer.cur - start), lexer.line
	};
}

Token lexer_next() {
	while (lexer.cur < lexer.end && (*lexer.cur == ' ' || *lexer.cur == '\n')) {
		lexer_advance();
	}	

	if (lexer.cur >= lexer.end) {
		return (Token){ TOK_EOF, lexer.cur, 0, lexer.line };
	}

	const char *start = lexer.cur;
	char c = lexer_advance();

	if (c >= '0' && c <= '9') {
		while (
			lexer.cur < lexer.end && ((*lexer.cur >= '0' && *lexer.cur <= '9') || *lexer.cur == '.')
		) {
			lexer_advance();
		}
		return make_token(TOK_NUM, start);
	}
	
	if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') {
		while (
			lexer.cur < lexer.end 
			&& (
				   (lexer.cur >= 'a' && lexer.cur <= 'z') 
				|| (lexer.cur >= 'A' && lexer.cur <= 'Z')
				|| (lexer.cur >= '0' && lexer.cur <= '9')
				|| (lexer.cur == '_')
			)
		) {
			lexer_advance();	
		}
		return make_token(TOK_ID, start);
	}
	
	switch (c) {
		case '+': return make_token(TOK_PLUS, start);
		case '-': return make_token(TOK_MINUS, start);
		case '*': return make_token(TOK_STAR, start);
		case '/': return make_token(TOK_SLASH, start);
		case '(': return make_token(TOK_LPAR, start);
		case ')': return make_token(TOK_RPAR, start);
		case '=': return make_token(TOK_EQ, start);
		case '^': return make_token(TOK_POW, start);
		case '@': return make_token(TOK_DOG, start);
		case ';': return make_token(TOK_SEMI, start);
	}
	
	return make_token(TOK_ERR, start);
}

void parser_advance() {
	cur = lexer_next();
}

void token_print(const Token *t) {
	log("%4d %-7s '%.*s'", t->line, token_name(t->type), (int)t->len, t->start);
}
	
static Arena arena = {0};
static Arena *arena_ptr = &arena;

void *alloc(usize size) {
	assert(arena_ptr);
	return arena_alloc(arena_ptr, size);
}

Ast *parse_primary() {
	if (cur.type == TOK_NUM) {
		Ast *n = alloc(sizeof(Ast));
		n->kind = AST_NUM;
		n->as.num.value = strtod(cur.start, nil);
		parser_advance();
		return n;
	}
	log("parse_primary expects num");
	return nil;
}

Ast *parse_mul() {
	Ast *left = parse_primary();	
	if (!left) return nil;
	while (cur.type == TOK_STAR || cur.type == TOK_SLASH) {
		Token_Type op = cur.type;
		parser_advance();
		Ast *right = parse_primary();
		if (!right) return nil;
		Ast *n = alloc(sizeof(Ast));
		n->kind = AST_BINOP;
		n->as.binop.lhs = left;
		n->as.binop.rhs = right;
		n->as.binop.op  = op;
		left = n;
	}
	return left;
}

Ast *parse_add() {
	Ast *left = parse_mul();
	if (!left) return nil;
	while (cur.type == TOK_PLUS || cur.type == TOK_MINUS) {
		Token_Type op = cur.type;
		parser_advance();
		Ast *right = parse_mul();
		if (!right) return nil;
		Ast *n = alloc(sizeof(Ast));
		n->kind = AST_BINOP;
		n->as.binop.lhs = left;
		n->as.binop.rhs = right;
		n->as.binop.op  = op;
		left = n;
	}
	return left;
}

void print_ast(const Ast* n, int d) {
	for (int i = 0; i < d; i++) {
		fputs(" ", stderr);
	}
	if (n->kind == AST_NUM) log("NUM %f", n->as.num.value);
	else {
		log("BINOP %s", token_name(n->as.binop.op));
		print_ast(n->as.binop.lhs, d + 1);
		print_ast(n->as.binop.rhs, d + 1);
	}
}

typedef enum { VAL_NUM } Value_Type;
typedef struct {
	Value_Type type;
	union { f64 num; } as;
} Value;

bool eval(const Ast *n, Value *out) {
	switch (n->kind) {
		case AST_NUM:
			out->type = VAL_NUM;
			out->as.num = n->as.num.value;
			return true;

		case AST_BINOP: {
			Value l, r;
			if (!eval(n->as.binop.lhs, &l)) return false;
			if (!eval(n->as.binop.rhs, &r)) return false;

			out->type = VAL_NUM;
			switch (n->as.binop.op) {
				case TOK_PLUS:  out->as.num = l.as.num + r.as.num; return true;	
				case TOK_MINUS: out->as.num = l.as.num - r.as.num; return true;	
				case TOK_STAR:  out->as.num = l.as.num * r.as.num; return true;	
				case TOK_SLASH: {
					if (r.as.num == 0) log("division by zero"); return false;
					out->as.num = l.as.num / r.as.num;
					return true;
				} 
				default: return false;
			}
		}
	}	
	return false;
}

int main(int argc, char **argv) {
	if (argc < 2) {
		return 1;
	}

	usize len;
	char *src = read_file(argv[1], &len);
	if (!src) return 1;

	lexer.src = src;
	lexer.cur = src;
	lexer.end = src + len;
	lexer.line = 1;
	parser_advance();
	Ast* a = parse_add();
	print_ast(a, 0);
	Value v;
	bool ok = eval(a, &v);
	if (!ok) {
		return 1;
	}
	log("%f", v.as.num); 




	
	arena_free(&arena);
	free(src);
	return 0;
}


