#pragma once

#include "Token.h"
#include "Arena.h"

enum class AstType {
	Num,
	Binop,
	Id,
	Assign,
	Block,
	Return,
	Call,
	EmbeddedCall,
	Fn,
};

struct Ast;

struct AstList {
	Ast** items = nullptr;
	usize count = 0;
};

struct Ast {
	AstType kind;
	union {	
		struct { f64 value; } num;
		struct { Ast *lhs, *rhs; TokenType op; } binop;
		struct { Ast *callee; AstList args; } call;
		struct { const char *name; usize len; } id;
		struct { Ast *target, *value; } assign;
		struct { AstList params; Ast *body; } fn;
		struct { AstList stmts; } block;
		struct { Ast *value; } ret;
	} as;
};

struct AstListBuilder {
	Ast** items = nullptr;
	usize count = 0;
	usize cap = 0;
};

Ast* NewAst(AstType kind);
Ast* NewAstAssign(Ast* target, Ast* value);
void AstListPush(AstListBuilder* b, Ast* a);
AstList AstListFinish(AstListBuilder* b);

inline void PrintAst(const Ast* a, int d) {
	for (int i = 0; i < d; i++) {
		fputs("  ", stderr);
	}

	switch (a->kind) {
		case AstType::Num:
			Log("NUM {}", a->as.num.value);
			break;
		case AstType::Binop:
			Log("BINOP {}", TokenName(a->as.binop.op));
			PrintAst(a->as.binop.lhs, d + 1);
			PrintAst(a->as.binop.rhs, d + 1);
			break;
		case AstType::Id: {
			str s(a->as.id.name, a->as.id.len);
			Log("ID {}", s);
			break;
		}
		case AstType::Assign:
			Log("ASSIGN");
			PrintAst(a->as.assign.target, d + 1);
			PrintAst(a->as.assign.value, d + 1);
			break;
		case AstType::Fn:
			Log("FUNCTION params={}", a->as.fn.params.count);
			for (usize i = 0; i < a->as.fn.params.count; i++) {
				for (int j = 0; j < d + 1; j++) fputs("  ", stderr);
				fputs("PARAM ", stderr);
				PrintAst(a->as.fn.params.items[i], d);
			}
			PrintAst(a->as.fn.body, d + 1);
			break;
		case AstType::Block:
			Log("BLOCK");
			for (usize i = 0; i < a->as.fn.params.count; i++) {
				PrintAst(a->as.block.stmts.items[i], d + 1);
			}
			break;
		case AstType::Return:
			Log("RETURN"); 
			PrintAst(a->as.ret.value, d + 1);
			break;
		case AstType::Call:
			Log("CALL args={}", a->as.call.args.count);
			PrintAst(a->as.call.callee, d + 1);
			for (usize i = 0; i < a->as.call.args.count; i++) {
				for (int j = 0; j < d + 1; j++) fputs("  ", stderr);
				fputs("ARG ", stderr);
				PrintAst(a->as.call.args.items[i], d);
			}
			break;
		case AstType::EmbeddedCall:
			Log("ECALL args={}", a->as.call.args.count);
			PrintAst(a->as.call.callee, d + 1);
			for (usize i = 0; i < a->as.call.args.count; i++) {
				for (int j = 0; j < d + 1; j++) fputs("  ", stderr);
				fputs("ARG ", stderr);
				PrintAst(a->as.call.args.items[i], d);
			}
			break;
	}
	
}
