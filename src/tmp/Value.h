#pragma once

enum class ValueType {
	Err,
	Nil,
	Num,
};

struct Value {
	ValueType type;
	union {
		f64 num;
	} as;
};
inline constexpr Value ValueError = { .type = ValueType::Err };
