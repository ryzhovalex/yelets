#pragma once
#include "base.h"

enum class TokenType {
	Num,
	Id,
	LBrace,
	RBrace,
	LParen,
	RParen,
	Quote,
	DQuote,
	Semi,
	Ref,
	True,
	False,
	Nil,
	Return,
	Assign,
	Block,
	Comma,

	Dog,
	Fn,
	If,
	Else,
	While,
	For,

	Plus,
	PlusEq,
	PlusPlus,
	Minus,
	MinusEq,
	MinusMinus,
	Star,
	StarEq,
	Slash,
	SlashEq,
	Percent,
	PercentEq,
	EqEq,
	Bang,
	BangEq,
	Lt,
	Le,
	Gt,
	Ge,
	And,
	Or,
	Pow,
	PowQ,

	Eof,
	Err,
};

struct Token {
	TokenType type;
	const char *start;
	usize len;
	u32 line;	
};

inline str TokenName(TokenType t) {
	switch (t) {
		case TokenType::Num: return "NUM";
		case TokenType::Id: return "ID";
		case TokenType::LBrace: return "LBRACE";
		case TokenType::RBrace: return "RBRACE";
		case TokenType::LParen: return "LPAR";
		case TokenType::RParen: return "RPAR";
		case TokenType::Quote: return "QUOTE";
		case TokenType::DQuote: return "DQUOTE";
		case TokenType::Semi: return "SEMI";
		case TokenType::Ref: return "REF";
		case TokenType::True: return "TRUE";
		case TokenType::False: return "FALSE";
		case TokenType::Nil: return "NIL";
		case TokenType::Comma: return "COMMA";
		case TokenType::Assign: return "ASSIGN";
		case TokenType::Block: return "BLOCK";

		case TokenType::Dog: return "DOG";
		case TokenType::Fn: return "FN";
		case TokenType::If: return "IF";
		case TokenType::Else: return "ELSE";
		case TokenType::While: return "WHILE";
		case TokenType::For: return "FOR";

		case TokenType::Plus: return "PLUS";
		case TokenType::PlusEq: return "PLUSEQ";
		case TokenType::PlusPlus: return "PLUSPLUS";
		case TokenType::Minus: return "MINUS";
		case TokenType::MinusEq: return "MINUSEQ";
		case TokenType::MinusMinus: return "MINUSMINUS";
		case TokenType::Star: return "STAR";
		case TokenType::StarEq: return "STAREQ";
		case TokenType::Slash: return "SLASH";
		case TokenType::SlashEq: return "SLASHEQ";
		case TokenType::Percent: return "PERCENT";
		case TokenType::PercentEq: return "PERCENTEQ";
		case TokenType::EqEq: return "EQEQ";
		case TokenType::Bang: return "BANG";
		case TokenType::BangEq: return "BANGEQ";
		case TokenType::Lt: return "LT";
		case TokenType::Le: return "LE";
		case TokenType::Gt: return "GT";
		case TokenType::Ge: return "GE";
		case TokenType::And: return "AND";
		case TokenType::Or: return "OR";
		case TokenType::Pow: return "POWER";
		case TokenType::PowQ: return "POWEREQ";

		case TokenType::Eof: return "EOF";
		case TokenType::Err: return "ERR";
	}
	Log("unknown token #{}", (int)t);
	return "UNKNOWN";
}

inline void TokenPrint(const Token *t) {
	str s(t->start, t->len);
	Log("{:4} {:<7} '{}'", t->line, TokenName(t->type), s);
}
