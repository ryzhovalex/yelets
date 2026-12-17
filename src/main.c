#include <stdio.h>
#include <stdlib.h>
#include "base.h"
#include "arena.h"
#include "token.h"

static char *read_file(const char *path, usize *out_len) {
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

typedef struct {
	const char *src;
	const char *cur;
	const char *end;
	i32        line;
} Lex;

static char advance(Lex *lex) {
	char c = *lex->cur++;
	if (c == '\n') lex->line++;
	return c;
}

static Tok make_tok(Lex *lex, Tok_Type t, const char *start) {
	return (Tok){
		t, start, (usize)(lex->cur - start), lex->line
	};
}

static Tok lex_next(Lex *lex) {
	while (lex->cur < lex->end && (*lex->cur == ' ' || *lex->cur == '\n')) {
		advance(lex);
	}	

	if (lex->cur >= lex->end) {
		return (Tok){ TOK_EOF, lex->cur, 0, lex->line };
	}

	const char *start = lex->cur;
	char c = advance(lex);

	if (c >= '0' && c <= '9') {
		while (
			lex->cur < lex->end && ((*lex->cur >= '0' && *lex->cur <= '9') || *lex->cur == '.')
		) {
			advance(lex);
		}
		return make_tok(lex, TOK_NUM, start);
	}
	
	if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') {
		while (
			lex->cur < lex->end 
			&& (
				(*lex->cur >= 'a' && lex->cur <= 'z') 
				|| (*lex->cur >= 'A' && *lex->cur <= 'Z')
				|| (*lex->cur >= '0' && *lex->cur <= '9')
				|| (*lex->cur == '_')
			)
		) {
			advance(lex);	
		}
		return make_tok(lex, TOK_ID, start);
	}
	
	switch (c) {
		case '+': return make_tok(lex, TOK_PLUS, start);
		case '-': return make_tok(lex, TOK_MINUS, start);
		case '*': return make_tok(lex, TOK_STAR, start);
		case '/': return make_tok(lex, TOK_SLASH, start);
		case '(': return make_tok(lex, TOK_LPAR, start);
		case ')': return make_tok(lex, TOK_RPAR, start);
		case '=': return make_tok(lex, TOK_EQ, start);
		case '^': return make_tok(lex, TOK_POW, start);
		case '@': return make_tok(lex, TOK_DOG, start);
		case ';': return make_tok(lex, TOK_SEMI, start);
	}
	
	return make_tok(lex, TOK_ERR, start);
}

static const char *tok_name(Tok_Type t) {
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

static void tok_print(const Tok *t) {
	log("%4d %-7s '%.*s'", t->line, tok_name(t->type), (int)t->len, t->start);
}

int main(int argc, char **argv) {
	if (argc < 2) {
		return 1;
	}

	usize len;
	char *src = read_file(argv[1], &len);
	if (!src) return 1;




	// lexer init
	Lex lex;
	lex.src = src;
	lex.cur = src;
	lex.end = src + len;
	lex.line = 1;
	for (;;) {
		Tok t = lex_next(&lex);
		tok_print(&t);
		if (t.type == TOK_EOF || t.type == TOK_ERR) break;
	}




	
	free(src);
	return 0;
}
