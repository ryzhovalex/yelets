#pragma once

#include "Lexer.h"

class Parser {
	Lexer lexer;
	
	Parser(Lexer lexer) : lexer(lexer) {}
	
	void Advance() {
		lexer.Next();
	}	
};
