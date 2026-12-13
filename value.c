#include "value.h"
#include <stdlib.h>
#include <string.h>

#define FLEX_VALUE_IS_OBJECT(x) ((intptr_t)(x)&2)
#define FLEX_VALUE_CREATE_STRING(x) ((flex_value_t)((intptr_t)(x)|2))
#define FLEX_VALUE_CREATE_ARRAY(x) ((flex_value_t)((intptr_t)(x)|3))
#define FLEX_VALUE_GET_OBJECT(x) ((struct flex_object*)((intptr_t)(x)&~3))
#define FLEX_VALUE_GET_STRING(x) ((struct flex_string*)((intptr_t)(x)&~3))
#define FLEX_VALUE_GET_ARRAY(x) ((struct flex_array*)((intptr_t)(x)&~3))

struct flex_object {
	size_t reference_count;
	size_t length;
	size_t capacity;
};

struct flex_string {
	struct flex_object parent;
	char string[];
};

struct flex_array {
	struct flex_object parent;
	flex_value_t elements[];
};

flex_value_t flex_value_increment_reference_count(flex_value_t value) {
	if (FLEX_VALUE_IS_OBJECT(value)) {
		FLEX_VALUE_GET_OBJECT(value)->reference_count += 1;
	}
	return value;
}

void flex_value_decrement_reference_count(flex_value_t value) {
	if (FLEX_VALUE_IS_OBJECT(value)) {
		struct flex_object* object = FLEX_VALUE_GET_OBJECT(value);
		object->reference_count -= 1;
		if (object->reference_count == 0) {
			if (FLEX_VALUE_GET_TYPE(value) == FLEX_VALUE_TYPE_ARRAY) {
				struct flex_array* array = (struct flex_array*)object;
				for (size_t i = 0; i < array->parent.length; ++i) {
					flex_value_decrement_reference_count(array->elements[i]);
				}
			}
			free(object);
		}
	}
}

flex_value_t flex_value_create_string(size_t length, const char* characters) {
	struct flex_string* string = malloc(sizeof(struct flex_string) + length + 1);
	string->parent.reference_count = 1;
	string->parent.length = length;
	string->parent.capacity = length;
	for (size_t i = 0; i < length; ++i) {
		string->string[i] = characters[i];
	}
	string->string[length] = '\0';
	return FLEX_VALUE_CREATE_STRING(string);
}

flex_value_t flex_value_create_array(size_t length, const flex_value_t* elements) {
	struct flex_array* array = malloc(sizeof(struct flex_array) + length * sizeof(flex_value_t));
	array->parent.reference_count = 1;
	array->parent.length = length;
	array->parent.capacity = length;
	for (size_t i = 0; i < length; ++i) {
		array->elements[i] = elements[i];
	}
	return FLEX_VALUE_CREATE_ARRAY(array);
}

size_t flex_value_get_length(flex_value_t value) {
	if (!FLEX_VALUE_IS_OBJECT(value)) {
		return 0;
	}
	return FLEX_VALUE_GET_OBJECT(value)->length;
}

const char* flex_value_get_string(flex_value_t value) {
	if (FLEX_VALUE_GET_TYPE(value) != FLEX_VALUE_TYPE_STRING) {
		return 0;
	}
	return FLEX_VALUE_GET_STRING(value)->string;
}

flex_value_t* flex_value_get_elements(flex_value_t value) {
	if (FLEX_VALUE_GET_TYPE(value) != FLEX_VALUE_TYPE_ARRAY) {
		return 0;
	}
	return FLEX_VALUE_GET_ARRAY(value)->elements;
}

flex_value_t flex_value_get_element(flex_value_t value, size_t index) {
	int type = FLEX_VALUE_GET_TYPE(value);
	if (type == FLEX_VALUE_TYPE_STRING) {
		struct flex_string* string = FLEX_VALUE_GET_STRING(value);
		if (index >= string->parent.length) {
			return FLEX_VALUE_UNDEFINED;
		}
		return FLEX_VALUE_CREATE_NUMBER(string->string[index]);
	}
	else if (type == FLEX_VALUE_TYPE_ARRAY) {
		struct flex_array* array = FLEX_VALUE_GET_ARRAY(value);
		if (index >= array->parent.length) {
			return FLEX_VALUE_UNDEFINED;
		}
		return flex_value_increment_reference_count(array->elements[index]);
	}
	else {
		return FLEX_VALUE_UNDEFINED;
	}
}

flex_value_t flex_value_splice_string(flex_value_t value, size_t index, size_t remove, size_t insert, const char* characters) {
	if (FLEX_VALUE_GET_TYPE(value) != FLEX_VALUE_TYPE_STRING) {
		return value;
	}
	struct flex_string* string = FLEX_VALUE_GET_STRING(value);
	size_t new_length = string->parent.length - remove + insert;
	if (string->parent.reference_count == 1 && new_length <= string->parent.capacity) {
		if (insert > remove) {
			for (size_t i = string->parent.length; i > index + remove; --i) {
				size_t new_i = i - remove + insert;
				string->string[new_i - 1] = string->string[i - 1];
			}
		}
		else if (remove > insert) {
			for (size_t i = index + remove; i < string->parent.length; ++i) {
				size_t new_i = i - remove + insert;
				string->string[new_i] = string->string[i];
			}
		}
		for (size_t i = 0; i < insert; ++i) {
			string->string[index + i] = characters[i];
		}
		string->string[new_length] = '\0';
		string->parent.length = new_length;
		return value;
	}
	else {
		size_t new_capacity = new_length;
		if (insert > remove && new_capacity < string->parent.capacity * 2) {
			new_capacity = string->parent.capacity * 2;
		}
		struct flex_string* new_string = malloc(sizeof(struct flex_string) + new_capacity + 1);
		new_string->parent.reference_count = 1;
		new_string->parent.length = new_length;
		new_string->parent.capacity = new_capacity;
		for (size_t i = 0; i < index; ++i) {
			new_string->string[i] = string->string[i];
		}
		for (size_t i = 0; i < insert; ++i) {
			new_string->string[index + i] = characters[i];
		}
		for (size_t i = index + remove; i < string->parent.length; ++i) {
			size_t new_i = i - remove + insert;
			new_string->string[new_i] = string->string[i];
		}
		new_string->string[new_length] = '\0';
		flex_value_decrement_reference_count(value);
		return FLEX_VALUE_CREATE_STRING(new_string);
	}
}

flex_value_t flex_value_splice_array(flex_value_t value, size_t index, size_t remove, size_t insert, const flex_value_t* elements) {
	if (FLEX_VALUE_GET_TYPE(value) != FLEX_VALUE_TYPE_ARRAY) {
		return value;
	}
	struct flex_array* array = FLEX_VALUE_GET_ARRAY(value);
	size_t new_length = array->parent.length - remove + insert;
	if (array->parent.reference_count == 1 && new_length <= array->parent.capacity) {
		for (size_t i = 0; i < remove; ++i) {
			flex_value_decrement_reference_count(array->elements[index + i]);
		}
		if (insert > remove) {
			for (size_t i = array->parent.length; i > index + remove; --i) {
				size_t new_i = i - remove + insert;
				array->elements[new_i - 1] = array->elements[i - 1];
			}
		}
		else if (remove > insert) {
			for (size_t i = index + remove; i < array->parent.length; ++i) {
				size_t new_i = i - remove + insert;
				array->elements[new_i] = array->elements[i];
			}
		}
		for (size_t i = 0; i < insert; ++i) {
			array->elements[index + i] = elements[i];
		}
		array->parent.length = new_length;
		return value;
	}
	else {
		size_t new_capacity = new_length;
		if (insert > remove && new_capacity < array->parent.capacity * 2) {
			new_capacity = array->parent.capacity * 2;
		}
		struct flex_array* new_array = malloc(sizeof(struct flex_array) + new_capacity * sizeof(flex_value_t));
		new_array->parent.reference_count = 1;
		new_array->parent.length = new_length;
		new_array->parent.capacity = new_capacity;
		for (size_t i = 0; i < index; ++i) {
			new_array->elements[i] = flex_value_increment_reference_count(array->elements[i]);
		}
		for (size_t i = 0; i < insert; ++i) {
			new_array->elements[index + i] = elements[i];
		}
		for (size_t i = index + remove; i < array->parent.length; ++i) {
			size_t new_i = i - remove + insert;
			new_array->elements[new_i] = flex_value_increment_reference_count(array->elements[i]);
		}
		flex_value_decrement_reference_count(value);
		return FLEX_VALUE_CREATE_ARRAY(new_array);
	}
}

int flex_value_compare(flex_value_t lhs, flex_value_t rhs) {
	// TODO: implement
	return 0;
}
