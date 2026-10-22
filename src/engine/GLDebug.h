#pragma once

#include <glad/gl.h>

// Stop in the debugger. __debugbreak() only exists on MSVC, __builtin_trap() covers GCC/Clang.
#if defined(_MSC_VER)
	#define DEBUG_BREAK() __debugbreak()
#else
	#define DEBUG_BREAK() __builtin_trap()
#endif

#define ASSERT(x) do { if (!(x)) DEBUG_BREAK(); } while (0)

// GLCall(...) wraps a GL call and reports any error it caused, with file and line.
// It is compiled out when NDEBUG is defined (CMake Release builds), so it costs nothing there.
// Always use braces around it inside an if/else, because it expands to several statements.
#ifndef NDEBUG
	#define GLCall(x) GLClearError();\
		x;\
		ASSERT(GLLogCall(#x, __FILE__, __LINE__))
#else
	#define GLCall(x) x
#endif

void GLClearError();
bool GLLogCall(const char* function, const char* file, int line);
