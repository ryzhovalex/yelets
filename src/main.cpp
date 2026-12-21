#define ARENA_IMPLEMENTATION
#include "Base.h"
#include "Token.h"
#include "Arena.h"
#include "Ast.h"
#include "Parser.h"
#include "Executor.h"

Arena arena;

char* ReadFile(const char* path, usize* out_len) {
	FILE *f = fopen(path, "rb");
	if (!f) {
		return nullptr;
	}

	if (fseek(f, 0, SEEK_END) != 0) {
		fclose(f);
		return nullptr;
	}

	long n = ftell(f);
	if (n < 0) {
		fclose(f);
		return nullptr;
	}
	rewind(f);

	char* buf = (char*)malloc((usize)n + 1);
	if (!buf) {
		fclose(f);
		return nullptr;
	}

	usize got = fread(buf, 1, (usize)n, f);
	if (got != (usize)n) {
		free(buf);
		fclose(f);
		return nullptr;
	}

	buf[n] = '\0';
	fclose(f);
	*out_len = (usize)n;
	return buf;
}

int main(int argc, char** argv) {
	if (argc < 2) return 1;

	usize len;
	char* src = ReadFile(argv[1], &len);
	if (!src) return 1;

	Parser parser{src, len};
	Executor executor{parser};
	Check(executor.Execute());	
	
	arena.Free();
	free(src);
	return 0;
}
