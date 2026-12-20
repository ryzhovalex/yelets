#define ARENA_IMPLEMENTATION
#define HT_IMPLEMENTATION
#include <stdlib.h>
#include <string.h>
#include "base.h"
#include "token.h"
#include "arena.h"
#include "ast.h"
#include "ht.h"

typedef struct {
	const char *src;
	const char *cur;
	const char *end;
	i32        line;
} Lexer;
static Lexer lexer;
static Token cur;

typedef struct {
	Ast **items;
	usize count;
	usize cap;
} Ast_List_Builder;

typedef enum { VAL_ERR, VAL_NONE, VAL_NUM } Value_Type;
typedef struct {
	Value_Type type;
	union { f64 num; } as;
} Value;
#define val_err (Value){ .type = VAL_ERR };

static Ast *parse_stmt();
static Ast *parse_block();
static Ast *parse_return();
static Ast *parse_expr();
static Ast *parse_primary();
static Ast *new_ast();
static Ast *new_ast_assign(Ast *target, Ast *value);
static bool token_match(Token_Type t);
static bool token_expect(Token_Type t);
static Value eval(const Ast *a);

static Arena arena = {0};
static Arena *arena_ptr = &arena;

void *ralloc(usize size) {
	assert(arena_ptr);
	return arena_alloc(arena_ptr, size);
}

static Ht(const char *, void *) ht = {
	.hasheq = ht_cstr_hasheq,
};

static void al_push(Ast_List_Builder *b, Ast *a) {
	if (b->count == b->cap) {
		b->cap = b->cap ? b->cap * 2 : 8;
		b->items = realloc(b->items, b->cap * sizeof(Ast *));
	}
	b->items[b->count++] = a;
}

static Ast_List al_finish(Ast_List_Builder *b) {
	Ast_List out = { null, 0 };	
	if (b->count == 0) {
		free(b->items);
		return out;
	}	
	out.items = ralloc(b->count);
	memcpy(out.items, b->items, b->count * sizeof(Ast *));
	out.count = b->count;
	free(b->items);
	return out;
}

char *read_file(const char *path, usize *out_len) {
	FILE *f = fopen(path, "rb");
	if (!f) {
		return null;
	}

	if (fseek(f, 0, SEEK_END) != 0) {
		fclose(f);
		return null;
	}

	long n = ftell(f);
	if (n < 0) {
		fclose(f);
		return null;
	}
	rewind(f);

	char *buf = malloc((usize)n + 1);
	if (!buf) {
		fclose(f);
		return null;
	}

	usize got = fread(buf, 1, (usize)n, f);
	if (got != (usize)n) {
		free(buf);
		fclose(f);
		return null;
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
				   (*lexer.cur >= 'a' && *lexer.cur <= 'z') 
				|| (*lexer.cur >= 'A' && *lexer.cur <= 'Z')
				|| (*lexer.cur >= '0' && *lexer.cur <= '9')
				|| (*lexer.cur == '_')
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
		case '=': return make_token(TOK_ASSIGN, start);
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

Ast *parse_primary() {
	if (cur.type == TOK_NUM) {
		Ast *a = new_ast(AST_NUM);
		a->as.num.value = strtod(cur.start, null);
		parser_advance();
		return a;
	}

	if (cur.type == TOK_ID) {
		Ast *a = new_ast(AST_ID);
		a->as.id.name = cur.start;
		a->as.id.len  = cur.len;
		parser_advance();

		// function call
		if (cur.type == TOK_LPAR) {
			parser_advance();
			Ast_List_Builder args = {0};
			if (cur.type != TOK_RPAR) {
				for (;;) {
					Ast *arg = parse_expr();
					if (!arg) { free(args.items); return null; }
					al_push(&args, arg);
					if (!token_match(TOK_COMMA)) break;
				}
			}
			if (!token_expect(TOK_RPAR)) { free(args.items); return null; }
			Ast *call = new_ast(AST_CALL);
			call->as.call.callee = a;
			call->as.call.args = al_finish(&args);
			return call;
		}
		
		return a;
	}

	if (token_match(TOK_LPAR)) {
		Ast *e = parse_expr();
		if (!e || !token_expect(TOK_RPAR)) return null;
		return e;
	}

	if (token_match(TOK_FN)) {
		if (!token_expect(TOK_LPAR)) return null;
		if (!token_expect(TOK_RPAR)) return null;  // @todo params handling will be here
		Ast *body = parse_block();
		Ast *fn = new_ast(AST_FN);
		fn->as.fn.body = body;
		return fn;
	}

	if (token_match(TOK_DOG)) {
		if (cur.type == TOK_ID) {
			Ast *a = new_ast(AST_ID);
			a->as.id.name = cur.start;
			a->as.id.len  = cur.len;
			parser_advance();
	
			// embedded function call
			if (cur.type == TOK_LPAR) {
				parser_advance();
				Ast_List_Builder args = {0};
				if (cur.type != TOK_RPAR) {
					for (;;) {
						Ast *arg = parse_expr();
						if (!arg) { free(args.items); return null; }
						al_push(&args, arg);
						if (!token_match(TOK_COMMA)) break;
					}
				}
				if (!token_expect(TOK_RPAR)) { free(args.items); return null; }
				Ast *call = new_ast(AST_ECALL);
				call->as.call.callee = a;
				call->as.call.args = al_finish(&args);
				return call;
			} else {
				return null;
			}
		} else {
			return null;
		}
	}

	if (token_match(TOK_EOF)) return null;
	
	log("unexpected token %s", token_name(cur.type));
	return null;
}

Ast *parse_mul() {
	Ast *left = parse_primary();	
	if (!left) return null;
	while (cur.type == TOK_STAR || cur.type == TOK_SLASH) {
		Token_Type op = cur.type;
		parser_advance();
		Ast *right = parse_primary();
		if (!right) return null;
		Ast *n = ralloc(sizeof(Ast));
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
	if (!left) return null;
	while (cur.type == TOK_PLUS || cur.type == TOK_MINUS) {
		Token_Type op = cur.type;
		parser_advance();
		Ast *right = parse_mul();
		if (!right) return null;
		Ast *n = ralloc(sizeof(Ast));
		n->kind = AST_BINOP;
		n->as.binop.lhs = left;
		n->as.binop.rhs = right;
		n->as.binop.op  = op;
		left = n;
	}
	return left;
}

// if current token is t, consume and return true, otherwise just return false
static bool token_match(Token_Type t) {
	if (cur.type != t) return false;
	parser_advance();
	return true;
}

// is current token is t, consume and return true, otherwise error and return false 
static bool token_expect(Token_Type t) {
	if (cur.type != t) {
		log("expected token %s, got %s", token_name(t), token_name(cur.type));
		return false;
	}	
	parser_advance();
	return true;
}

static Ast *parse_expr() {
	return parse_add();	
}

static Ast *parse_stmt() {
	if (token_match(TOK_RETURN)) return parse_return();
	if (cur.type == TOK_LBRACE) return parse_block();

	Ast *e = parse_expr();
	if (!e) return null;

	if (token_match(TOK_ASSIGN)) {
		Ast *v = parse_expr();
		if (!v) return null;
		token_match(TOK_SEMI);
		return new_ast_assign(e, v);
	}
	token_match(TOK_SEMI);
	return e;
}

static Ast *parse_block() {
	if (!token_expect(TOK_LBRACE)) return null;
	Ast_List_Builder b = {0};
	while (cur.type != TOK_RBRACE && cur.type != TOK_EOF) {
		Ast *s = parse_stmt();
		if (!s) {
			free(b.items);
			return null;
		}
		al_push(&b, s);
	}
	if (!token_expect(TOK_RBRACE)) {
		free(b.items);
		return null;
	}
	Ast *a = new_ast(AST_BLOCK);
	a->as.block.stmts = al_finish(&b);
	return a;
}

static Ast *parse_return() {
	Ast *v = parse_expr(); 
	Ast *a = new_ast(AST_RETURN);	
	a->as.ret.value = v;
	return a;
}

static Ast *new_ast(Ast_Kind k) {
	Ast *a = ralloc(sizeof(Ast));
	a->kind = k;
	return a;
}

static Ast *new_ast_binop(Token_Type op, Ast *l, Ast *r) {
	Ast *a = new_ast(AST_BINOP);	
	a->as.binop.lhs = l;
	a->as.binop.rhs = r;
	a->as.binop.op  = op;
	return a;
}

static Ast *new_ast_assign(Ast *target, Ast *value) {
	Ast *a = new_ast(AST_ASSIGN);	
	a->as.assign.target = target;
	a->as.assign.value = value;
	return a;
}

void print_ast(const Ast* a, int d) {
	for (int i = 0; i < d; i++) {
		fputs("  ", stderr);
	}

	switch (a->kind) {
		case AST_NUM:
			log("NUM %g", a->as.num.value);
			break;
		case AST_BINOP:
			log("BINOP %s", token_name(a->as.binop.op));
			print_ast(a->as.binop.lhs, d + 1);
			print_ast(a->as.binop.rhs, d + 1);
			break;
		case AST_ID:
			log("ID %.*s", a->as.id.len, a->as.id.name);
			break;
		case AST_ASSIGN:
			log("ASSIGN");
			print_ast(a->as.assign.target, d + 1);
			print_ast(a->as.assign.value, d + 1);
			break;
		case AST_FN:
			log("FN params=%zu", a->as.fn.params.count);
			for (usize i = 0; i < a->as.fn.params.count; i++) {
				for (int j = 0; j < d + 1; j++) fputs("  ", stderr);
				fputs("PARAM ", stderr);
				print_ast(a->as.fn.params.items[i], d);
			}
			print_ast(a->as.fn.body, d + 1);
			break;
		case AST_BLOCK:
			log("BLOCK");
			for (usize i = 0; i < a->as.fn.params.count; i++) {
				print_ast(a->as.block.stmts.items[i], d + 1);
			}
			break;
		case AST_RETURN:
			log("RETURN"); 
			print_ast(a->as.ret.value, d + 1);
			break;
		case AST_CALL:
			log("CALL args=%zu", a->as.call.args.count);
			print_ast(a->as.call.callee, d + 1);
			for (usize i = 0; i < a->as.call.args.count; i++) {
				for (int j = 0; j < d + 1; j++) fputs("  ", stderr);
				fputs("ARG ", stderr);
				print_ast(a->as.call.args.items[i], d);
			}
			break;
		case AST_ECALL:
			log("ECALL args=%zu", a->as.call.args.count);
			print_ast(a->as.call.callee, d + 1);
			for (usize i = 0; i < a->as.call.args.count; i++) {
				for (int j = 0; j < d + 1; j++) fputs("  ", stderr);
				fputs("ARG ", stderr);
				print_ast(a->as.call.args.items[i], d);
			}
			break;
	}
	
}

// Allocate a nul-terminated string out of non-nul-terminated.
static char *allocs(const char *s, usize len) {
	char *s2 = malloc(len + 1);
	memcpy(s2, s, len);
	s2[len] = '\0';
	return s2;
}

static Value resolve_id(const char *name) {
	f64 **x = ht_find(&ht, name);
	return (Value){ .type = VAL_NUM, .as.num = **x };
}

static Value resolve_id_from_ast(Ast *a) {
	assert(a->kind == AST_ID);
	// @perf bad that we have to call allocs to prepare a string for resolve_id
	const char *name = allocs(a->as.id.name, a->as.id.len);
	Value v = resolve_id(name);
	free(name);
	return v;
}

static Value y_call(Ast *a) {
	assert(a->kind == AST_CALL || a->kind == AST_ECALL);
	Ast_List args = a->as.call.args;
	f64 *resolved_args = malloc(args.count);
	
	const char *name = a->as.call.callee->as.id.name;
	usize len = a->as.call.callee->as.id.len;
	log("execute ecall '%.*s' with args:", len, name);	
	
	for (int i = 0; i < args.count; i++) {
		Ast *a = args.items[i];	
		assert(a->kind == AST_ID || a->kind == AST_NUM);
		Value v = eval(a);
		assert(v.type == VAL_NUM);
		resolved_args[i] = v.as.num;
		
		fputs("\t", stderr);
		log("arg %g", resolved_args[i]);
	}

	if (len == sizeof("print") - 1 && memcmp(name, "print", len) == 0) {
		for (int i = 0; i < args.count; i++) {
			printf("%g", resolved_args[i]);
			if (i < args.count-1) {
				printf(", ");	
			}
		}
		printf("\n");
	}
	
	return (Value) { .type = VAL_NONE };
}

static Value eval(const Ast *a) {
	switch (a->kind) {
		case AST_NUM:
			return (Value){ .type = VAL_NUM, .as.num = a->as.num.value };

        case AST_BINOP: {
            Value l = eval(a->as.binop.lhs);
            Value r = eval(a->as.binop.rhs);
            f64 x = l.as.num, y = r.as.num;
            switch (a->as.binop.op) {
                case TOK_PLUS:  return (Value){ .type = VAL_NUM, .as.num = x + y };
                case TOK_MINUS: return (Value){ .type = VAL_NUM, .as.num = x - y };
                case TOK_STAR:  return (Value){ .type = VAL_NUM, .as.num = x * y };
                case TOK_SLASH: return (Value){ .type = VAL_NUM, .as.num = y == 0 ? 0 : x / y };
            }
			return val_err;
        }

		case AST_ASSIGN: {
			assert(a->as.assign.target->kind == AST_ID);
			// memcpy(, a->as.assign.target->as.id.name, a->as.assign.target->as.id.len);
			Value v = eval(a->as.assign.value);
			if (v.type == VAL_ERR) {
				return v;
			}
			usize len = a->as.assign.target->as.id.len;
			char *name = ralloc(len + 1);
			memcpy(name, a->as.assign.target->as.id.name, len);
			name[len] = '\0';
			f64 *x = ralloc(sizeof(f64));
			*x = v.as.num;  
			*ht_put(&ht, name) = x;
			return (Value){ .type = VAL_NONE };
		}

		case AST_ID: {
			return resolve_id_from_ast(a);
		}

		case AST_ECALL: {
			return y_call(a);
		}
	}	
	return val_err;
}

static void execute() {	
	int i = 0;
	for (;;) {
		Ast* a = parse_stmt();
		if (a == null) break;
		
		print_ast(a, 0);
		Value v = eval(a);
		if (v.type == VAL_ERR) return 1;
		
		if (i == 0) {
			f64 **x = ht_find(&ht, "a");
			log("%g", **x); 
		} else {
			f64 **x = ht_find(&ht, "b");
			log("%g", **x); 
		}

		i++;
	}
}

/*
Call chain:
	parse_program
	 └─ parse_stmt (loop until EOF)
	     ├─ parse_block  → parse_stmt (loop until })
	     ├─ parse_expr   → parse_add → parse_mul → parse_unary → parse_postfix → parse_primary
	     └─ ...
*/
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
	execute();


	
	arena_free(&arena);
	free(src);
	return 0;
}



