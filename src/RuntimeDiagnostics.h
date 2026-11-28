#pragma once

#include <cstddef>

constexpr size_t kRuntimeMemoryPrefixSize = 192;

// Writes the opening brace and memory fields of a JSON object.
int formatRuntimeMemoryPrefix(char *buffer, size_t size);
