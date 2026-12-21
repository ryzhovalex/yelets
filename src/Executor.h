#pragma once

#include "Parser.h"

class Executor {
public:
	Parser parser;
	static Value Evaluate(const Ast* a); 
	
	Executor(Parser parser) : parser(parser) {}
	
	void Execute() {	
		int i = 0;
		for (;;) {
			Ast* a = parse_stmt();
			if (a == null) break;
			
			print_ast(a, 0);
			Value v = ExecuteAst(a);
			if (v.type == VAL_ERR) return 1;
			
			if (i == 0) {
				f64 **x = ht_find(&ht, "a");
				Log("%g", **x); 
			} else {
				f64 **x = ht_find(&ht, "b");
				Log("%g", **x); 
			}
	
			i++;
		}
	}

private:
	void Advance() {
		parser.Next();
	}	

	Value Call(Ast *a) {
		assert(a->kind == AstType::Call || a->kind == AstType::EmbeddedCall);
		Ast_List args = a->as.call.args;
		f64 *resolved_args = (f64*)malloc(args.count);
		
		const char *name = a->as.call.callee->as.id.name;
		usize len = a->as.call.callee->as.id.len;
		Log("execute ecall '%.*s' with args:", len, name);	
		
		for (int i = 0; i < args.count; i++) {
			Ast *a = args.items[i];	
			assert(a->kind == AstType::Id || a->kind == AstType::Num);
			Value v = ExecuteAst(a);
			assert(v.type == ValueType::Num);
			resolved_args[i] = v.as.num;
			
			fputs("\t", stderr);
			Log("arg %g", resolved_args[i]);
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
		
		return (Value) { .type = ValueType::Nil };
	}
	
	Value ExecuteAst(const Ast *a) {
		switch (a->kind) {
			case AstType::Num:
				return (Value){ .type = ValueType::Num, .as.num = a->as.num.value };
	
	        case AstType::Binop: {
	            Value l = ExecuteAst(a->as.binop.lhs);
	            Value r = ExecuteAst(a->as.binop.rhs);
	            f64 x = l.as.num, y = r.as.num;
	            switch (a->as.binop.op) {
	                case TokenType::Plus:  return (Value){ .type = ValueType::Num, .as.num = x + y };
	                case TokenType::Minus: return (Value){ .type = ValueType::Num, .as.num = x - y };
	                case TokenType::Star:  return (Value){ .type = ValueType::Num, .as.num = x * y };
	                case TokenType::Slash: return (Value){ .type = ValueType::Num, .as.num = y == 0 ? 0 : x / y };
	            }
				return val_err;
	        }
	
			case AstType::Assign: {
				assert(a->as.assign.target->kind == AstType::Id);
				// memcpy(, a->as.assign.target->as.id.name, a->as.assign.target->as.id.len);
				Value v = ExecuteAst(a->as.assign.value);
				if (v.type == ValueType::Err) {
					return v;
				}
				usize len = a->as.assign.target->as.id.len;
				char *name = arena.Alloc(len + 1);
				memcpy(name, a->as.assign.target->as.id.name, len);
				name[len] = '\0';
				f64 *x = arena.Alloc(sizeof(f64));
				*x = v.as.num;  
				*ht_put(&ht, name) = x;
				return (Value){ .type = ValueType::Nil };
			}
	
			case AstType::Id: {
				return ResolveIdFromAst(a);
			}
	
			case AstType::EmbeddedCall: {
				return Call(a);
			}
		}	
		return val_err;
	}

	// Allocate a nul-terminated string out of non-nul-terminated.
	char* Allocs(const char *s, usize len) {
		char *s2 = malloc(len + 1);
		memcpy(s2, s, len);
		s2[len] = '\0';
		return s2;
	}

	Value ResolveId(const char* name) {
		f64 **x = ht_find(&ht, name);
		return (Value){ .type = ValueType::Num, .as.num = **x };
	}

	Value ResolveIdFromAst(Ast *a) {
		assert(a->kind == AstType::Id);
		// @perf bad that we have to call allocs to prepare a string for resolve_id
		const char *name = Allocs(a->as.id.name, a->as.id.len);
		Value v = ResolveId(name);
		free(name);
		return v;
	}
};
