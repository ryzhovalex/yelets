#pragma once

#include "Value.h"

struct CStrHash {
	// @ai deepseek
    usize operator()(const char* s) const {
        usize h = 14695981039346656037ULL; // FNV-1a 64-bit
        for (; *s; ++s) {
            h ^= (unsigned char)*s;
            h *= 1099511628211ULL;
        }
        return h;
    }
};

struct CStrEq {
	// @ai deepseek
    bool operator()(const char* a, const char* b) const {
        return std::strcmp(a, b) == 0;
    }
};

struct Environment {
	// add explicit hash to compare c-strings instead of pointers to them for the hashing
	unordered_map<const char*, Value, CStrHash, CStrEq> data;
	Environment* parent = nullptr;

	explicit Environment(Environment* p = nullptr) : parent(p) {}

	Value Get(const char* name) const {
		for (const Environment* e = this; e; e = e->parent) {
			auto it = e->data.find(name);
			if (it != e->data.end()) {
				return it->second;
			}
		}	
		return Value{ .type = ValueType::Nil };
	}

	bool Define(const char* name, Value v) {
		data.insert_or_assign(name, v);
		return true;
	}

	bool Set(const char* name, Value v) {
		for (Environment* e = this; e; e = e->parent) {
			auto it = e->data.find(name);
			if (it != e->data.end()) {
				it->second = v;
				return true;
			}
		}
		return Define(name, v);			
	}
};
