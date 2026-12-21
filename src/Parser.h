#pragma once

#include "Token.h"

extern Arena arena;

class Parser {
public:
	Parser(char* src, usize len) : src(src), cur(src), end(src+len) {}

	char Advance() {
		char c = *cur++;	
		if (c == '\n') line++;
		return c;
	}

	void NextToken() {
		currentToken = Next();
	}

	Token MakeToken(TokenType t, const char* start) {
		return Token{ t, start, usize(cur - start), line };
	}

	Token Next() {
		while (cur < end && (*cur == ' ' || *cur == '\n')) {
			Advance();
		}	
	
		if (cur >= end) {
			return Token{ TokenType::Eof, cur, 0, line };
		}
	
		const char *start = cur;
		char c = Advance();
	
		if (c >= '0' && c <= '9') {
			while (
				cur < end && ((*cur >= '0' && *cur <= '9') || *cur == '.')
			) {
				Advance();
			}
			return MakeToken(TokenType::Num, start);
		}
		
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') {
			while (
				cur < end 
				&& (
					   (*cur >= 'a' && *cur <= 'z') 
					|| (*cur >= 'A' && *cur <= 'Z')
					|| (*cur >= '0' && *cur <= '9')
					|| (*cur == '_')
				)
			) {
				Advance();	
			}
			return MakeToken(TokenType::Id, start);
		}
		
		switch (c) {
			case '+': return MakeToken(TokenType::Plus, start);
			case '-': return MakeToken(TokenType::Minus, start);
			case '*': return MakeToken(TokenType::Star, start);
			case '/': return MakeToken(TokenType::Slash, start);
			case '(': return MakeToken(TokenType::LParen, start);
			case ')': return MakeToken(TokenType::RParen, start);
			case '=': return MakeToken(TokenType::Assign, start);
			case '^': return MakeToken(TokenType::Pow, start);
			case '@': return MakeToken(TokenType::Dog, start);
			case ';': return MakeToken(TokenType::Semi, start);
		}
		
		return MakeToken(TokenType::Err, start);
	}
	
	Ast* ParseStatement() {
		if (TokenMatch(TokenType::Return)) return ParseReturn();
		if (currentToken.type == TokenType::LBrace) return ParseBlock();
	
		Ast *e = ParseExpression();
		if (!e) return nullptr;
	
		if (TokenMatch(TokenType::Assign)) {
			Ast *v = ParseExpression();
			if (!v) return nullptr;
			TokenMatch(TokenType::Semi);
			return NewAstAssign(e, v);
		}
		TokenMatch(TokenType::Semi);
		return e;
	}
	
	Ast* ParseExpression() {
		ParseAdd();
	}
	
	Ast* ParseBlock() {
		if (!TokenExpect(TokenType::LBrace)) return nullptr;
		AstListBuilder b{};
		while (currentToken.type != TokenType::RBrace && currentToken.type != TokenType::Eof) {
			Ast *s = ParseStatement();
			if (!s) {
				free(b.items);
				return nullptr;
			}
			AstListPush(&b, s);
		}
		if (!TokenExpect(TokenType::RBrace)) {
			free(b.items);
			return nullptr;
		}
		Ast *a = NewAst(AstType::Block);
		a->as.block.stmts = AstListFinish(&b);
		return a;
	}

	Ast *ParseMult() {
		Ast *left = ParsePrimary();	
		if (!left) return nullptr;
		while (currentToken.type == TokenType::Star || currentToken.type == TokenType::Slash) {
			TokenType op = currentToken.type;
			NextToken();
			Ast *right = ParsePrimary();
			if (!right) return nullptr;
			Ast *n = arena.Alloc<Ast>();
			n->kind = AstType::Binop;
			n->as.binop.lhs = left;
			n->as.binop.rhs = right;
			n->as.binop.op  = op;
			left = n;
		}
		return left;
	}
	
	Ast *ParseAdd() {
		Ast *left = ParseMult();
		if (!left) return nullptr;
		while (currentToken.type == TokenType::Plus || currentToken.type == TokenType::Minus) {
			TokenType op = currentToken.type;
			NextToken();
			Ast *right = ParseMult();
			if (!right) return nullptr;
			Ast *n = arena.Alloc<Ast>();
			n->kind = AstType::Binop;
			n->as.binop.lhs = left;
			n->as.binop.rhs = right;
			n->as.binop.op  = op;
			left = n;
		}
		return left;
	}
	
	Ast* ParseReturn() {
		Ast *v = ParseExpression(); 
		Ast *a = NewAst(AstType::Return);	
		a->as.ret.value = v;
		return a;
	}
	
	Ast* ParsePrimary() {
		if (currentToken.type == TokenType::Num) {
			Ast *a = NewAst(AstType::Num);
			a->as.num.value = strtod(currentToken.start, nullptr);
			NextToken();
			return a;
		}
	
		if (currentToken.type == TokenType::Id) {
			Ast *a = NewAst(AstType::Id);
			a->as.id.name = currentToken.start;
			a->as.id.len  = currentToken.len;
			NextToken();
	
			// function call
			if (currentToken.type == TokenType::LParen) {
				NextToken();
				AstListBuilder args{};
				if (currentToken.type != TokenType::RParen) {
					for (;;) {
						Ast *arg = ParseExpression();
						if (!arg) { free(args.items); return nullptr; }
						AstListPush(&args, arg);
						if (!TokenMatch(TokenType::Comma)) break;
					}
				}
				if (!TokenExpect(TokenType::RParen)) { free(args.items); return nullptr; }
				Ast *call = NewAst(AstType::Call);
				call->as.call.callee = a;
				call->as.call.args = AstListFinish(&args);
				return call;
			}
			
			return a;
		}
	
		if (TokenMatch(TokenType::LParen)) {
			Ast *e = ParseExpression();
			if (!e || !TokenExpect(TokenType::RParen)) return nullptr;
			return e;
		}
	
		if (TokenMatch(TokenType::Function)) {
			if (!TokenExpect(TokenType::LParen)) return nullptr;
			if (!TokenExpect(TokenType::RParen)) return nullptr;  // @todo params handling will be here
			Ast *body = ParseBlock();
			Ast *fn = NewAst(AstType::Function);
			fn->as.fn.body = body;
			return fn;
		}
	
		if (TokenMatch(TokenType::Dog)) {
			if (currentToken.type == TokenType::Id) {
				Ast *a = NewAst(AstType::Id);
				a->as.id.name = currentToken.start;
				a->as.id.len  = currentToken.len;
				NextToken();
		
				// embedded function call
				if (currentToken.type == TokenType::LParen) {
					NextToken();
					AstListBuilder args{};
					if (currentToken.type != TokenType::RParen) {
						for (;;) {
							Ast *arg = ParseExpression();
							if (!arg) { free(args.items); return nullptr; }
							AstListPush(&args, arg);
							if (!TokenMatch(TokenType::Comma)) break;
						}
					}
					if (!TokenExpect(TokenType::RParen)) { free(args.items); return nullptr; }
					Ast *call = NewAst(AstType::EmbeddedCall);
					call->as.call.callee = a;
					call->as.call.args = AstListFinish(&args);
					return call;
				} else {
					return nullptr;
				}
			} else {
				return nullptr;
			}
		}
	
		if (TokenMatch(TokenType::Eof)) return nullptr;
		
		Log("unexpected token %s", TokenName(currentToken.type));
		return nullptr;
	}
	
	// if current token is t, consume and return true, otherwise just return false
	bool TokenMatch(TokenType t) {
		if (currentToken.type != t) return false;
		NextToken();
		return true;
	}
	
	// is current token is t, consume and return true, otherwise error and return false 
	bool TokenExpect(TokenType t) {
		if (currentToken.type != t) {
			Log("expected token %s, got %s", TokenName(t), TokenName(currentToken.type));
			return false;
		}	
		NextToken();
		return true;
	}

private:
	const char* src;
	const char* cur;
	const char* end;
	u32 line = 1;
	Token currentToken;
};

