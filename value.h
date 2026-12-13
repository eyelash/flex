#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void* flex_value_t;

#define FLEX_VALUE_TYPE_NUMBER 0
#define FLEX_VALUE_TYPE_UNDEFINED 1
#define FLEX_VALUE_TYPE_STRING 2
#define FLEX_VALUE_TYPE_ARRAY 3

#define FLEX_VALUE_UNDEFINED ((flex_value_t)1)
#define FLEX_VALUE_GET_TYPE(x) ((intptr_t)(x)&3)
#define FLEX_VALUE_CREATE_NUMBER(x) ((flex_value_t)((intptr_t)(x)<<2))
#define FLEX_VALUE_GET_NUMBER(x) ((intptr_t)(x)>>2)

flex_value_t flex_value_increment_reference_count(flex_value_t value);
void flex_value_decrement_reference_count(flex_value_t value);

flex_value_t flex_value_create_string(size_t length, const char* characters);
flex_value_t flex_value_create_array(size_t length, const flex_value_t* elements);

size_t flex_value_get_length(flex_value_t value);
const char* flex_value_get_string(flex_value_t value);
flex_value_t* flex_value_get_elements(flex_value_t value);
flex_value_t flex_value_get_element(flex_value_t value, size_t index);

flex_value_t flex_value_splice_string(flex_value_t value, size_t index, size_t remove, size_t insert, const char* characters);
flex_value_t flex_value_splice_array(flex_value_t value, size_t index, size_t remove, size_t insert, const flex_value_t* elements);

int flex_value_compare(flex_value_t lhs, flex_value_t rhs);

#ifdef __cplusplus
}
#endif
