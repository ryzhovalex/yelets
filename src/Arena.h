#pragma once

#include "base.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <utility>

struct Arena {
	struct Chunk {
		Chunk* next;
		usize used;
		usize cap;
		byte data[];
	};

	Chunk* head = nullptr;

	Arena() = default;
	Arena(const Arena&) = delete;
	Arena& operator=(const Arena&) = delete;
	~Arena() { FreeAll(); }

	void* Alloc(usize size, usize align = alignof(std::max_align_t)) {
		// round size up to alignment, keep chunk aligned too
		if (align < alignof(void*)) align = alignof(void*);
		size = (size + align - 1) & ~(align - 1);

		if (!head) {
			head = NewChunk(size > 4096 ? size : 4096);
		}

		// align the next pointer inside the current chunk
		usize base = reinterpret_cast<usize>(head->data + head->used);
		usize pad = (align - (base % align)) % align;

		if (head->used + pad + size > head->cap) {
			Chunk* c = NewChunk(size + align > 4096 ? size + align : 4096);
			c->next = head;
			head = c;
			pad = 0;
		}

		void* p = head->data + head->used + pad;
		head->used += pad + size;
		return p;
	}

	template <class T, class... Args>
	T* Create(Args&&... args) {
		void* p = Alloc(sizeof(T), alignof(T));	
		return new (p) T(std::forward<Args>(args)...);
	}

	template <class T>
	T* Alloc() {
		return static_cast<T*>(Alloc(sizeof(T), alignof(T)));
	}

	void FreeAll() {
		Chunk* c = head;
		while (c) {
			Chunk* n = c->next;
			std::free(c);
			c = n;
		}
		head = nullptr;
	}

private:
	static Chunk* NewChunk(usize cap) {
		auto* c = static_cast<Chunk*>(std::malloc(sizeof(Chunk) + cap));
		if (!c) return nullptr;
		c->next = nullptr;
		c->used = 0;
		c->cap = cap;
		return c;
	}
};
