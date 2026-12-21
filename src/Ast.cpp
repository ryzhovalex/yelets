#include "Ast.h"
#include "Arena.h"
#include <cstdlib>
#include <cstring>

extern Arena arena;

Ast* NewAst(AstType kind) {
	Ast* a = static_cast<Ast*>(arena.Alloc<Ast>());
	a->kind = kind;
	return a;
}

Ast* NewAstAssign(Ast* target, Ast* value) {
	Ast* a = NewAst(AstType::Assign);
	a->as.assign.target = target;
	a->as.assign.value = value;
	return a;
}

void AstListPush(AstListBuilder* b, Ast* a) {
	if (b->count == b->cap) {
		b->cap = b->cap ? b->cap * 2 : 8;
		b->items = static_cast<Ast**>(std::realloc(b->items, b->cap * sizeof(Ast*)));
	}
	b->items[b->count++] = a;
}

AstList AstListFinish(AstListBuilder* b) {
	AstList out{};	
	if (b->count == 0) {
		std::free(b->items);
		return out;
	}
	out.items = static_cast<Ast**>(arena.Alloc(b->count * sizeof(Ast*)));
	std::memcpy(out.items, b->items, b->count * sizeof(Ast*));
	out.count = b->count;
	std::free(b->items);
	return out;
}
