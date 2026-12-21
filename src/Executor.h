#pragma once

#include "Base.h"
#include "Parser.h"
#include "Environment.h"

class Executor {
public:
	Parser parser;
	Environment env{};
	
	Executor(Parser parser) : parser(parser) {}
	
	bool Execute() {	
		parser.Advance();
		
		int i = 0;
		for (;;) {
			Ast* a = parser.ParseStatement();
			if (a == nullptr) break;
			
			PrintAst(a, 0);
			Value v = ExecuteAst(a);
			if (v.type == ValueType::Err) return false;
			
			if (i == 0) {
				v = env.Get("a");
				Log("{}", v.as.num); 
			} else {
				v = env.Get("b");
				Log("{}", v.as.num); 
			}
	
			i++;
		}
		
		return true;
	}

private:
	void Advance() {
		parser.Next();
	}	

	Value Call(const Ast* a) {
		assert(a->kind == AstType::Call || a->kind == AstType::EmbeddedCall);
		AstList args = a->as.call.args;
		f64 *resolved_args = (f64*)malloc(args.count);
		
		const char *name = a->as.call.callee->as.id.name;
		usize len = a->as.call.callee->as.id.len;
		str s(name, len);
		Log("execute ecall '{}' with args:", s);	
		
		for (int i = 0; i < args.count; i++) {
			Ast *a = args.items[i];	
			assert(a->kind == AstType::Id || a->kind == AstType::Num);
			Value v = ExecuteAst(a);
			assert(v.type == ValueType::Num);
			resolved_args[i] = v.as.num;
			
			fputs("\t", stderr);
			Log("arg {}", resolved_args[i]);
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
		
		return Value{ .type = ValueType::Nil };
	}
	
	Value ExecuteAst(const Ast* a) {
		switch (a->kind) {
			case AstType::Num:
				return Value{ .type = ValueType::Num, .as = { .num = a->as.num.value } };
	
	        case AstType::Binop: {
	            Value l = ExecuteAst(a->as.binop.lhs);
	            Value r = ExecuteAst(a->as.binop.rhs);
	            f64 x = l.as.num, y = r.as.num;
	            switch (a->as.binop.op) {
	                case TokenType::Plus:  return Value{ .type = ValueType::Num, .as = { .num = x + y } };
	                case TokenType::Minus: return Value{ .type = ValueType::Num, .as = { .num = x - y } };
	                case TokenType::Star:  return Value{ .type = ValueType::Num, .as = { .num = x * y } };
	                case TokenType::Slash: return Value{ .type = ValueType::Num, .as = { .num = y == 0 ? 0 : x / y } };
	            }
				return ValueError;
	        }
	
			case AstType::Assign: {
				assert(a->as.assign.target->kind == AstType::Id);
				// memcpy(, a->as.assign.target->as.id.name, a->as.assign.target->as.id.len);
				Value v = ExecuteAst(a->as.assign.value);
				if (v.type == ValueType::Err) {
					return v;
				}
				usize len = a->as.assign.target->as.id.len;
				char* name = (char*)arena.Alloc(len + 1);
				memcpy(name, a->as.assign.target->as.id.name, len);
				name[len] = '\0';
				env.Set(name, v);
				return Value{ .type = ValueType::Nil };
			}
	
			case AstType::Id: {
				return ResolveIdFromAst(a);
			}
	
			case AstType::EmbeddedCall: {
				return Call(a);
			}
		}	
		return ValueError;
	}

	// Allocate a nul-terminated string out of non-nul-terminated.
	char* Mallocs(const char *s, usize len) {
		char* s2 = (char*)malloc(len + 1);
		memcpy(s2, s, len);
		s2[len] = '\0';
		return s2;
	}

	Value ResolveId(const char* name) {
		return env.Get(name);
	}

	Value ResolveIdFromAst(const Ast* a) {
		assert(a->kind == AstType::Id);
		// @perf bad that we have to call allocs to prepare a string for resolve_id
		//       possible solution to have proper nul-terminated names once we allocate them
		//       in the Arena
		char* name = Mallocs(a->as.id.name, a->as.id.len);
		Value v = ResolveId(name);
		free(name);
		return v;
	}
};
