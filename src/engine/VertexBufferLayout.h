#pragma once

#include <type_traits>
#include <vector>

#include "engine/GLDebug.h"

struct VertexBufferElements
{
	unsigned int type;
	unsigned int count;
	unsigned char normalized;

	static unsigned int GetSizeofType(unsigned int type)
	{
		switch (type)
		{
			case GL_FLOAT: return 4;
			case GL_UNSIGNED_INT: return 4;
			case GL_UNSIGNED_BYTE: return 1;
		}
		ASSERT(false);
		return 0;
	}
};

class VertexBufferLayout
{
private:
	std::vector<VertexBufferElements> m_Elements;
	unsigned int m_Stride;

	template<typename T>
	struct AlwaysFalse : std::false_type {};

public:
	VertexBufferLayout() : m_Stride(0) {}

	// One template with if constexpr instead of explicit specializations inside the class.
	// MSVC accepts the specialization form, but GCC and Clang reject it.
	template<typename T>
	void Push(unsigned int count)
	{
		if constexpr (std::is_same_v<T, float>)
		{
			m_Elements.push_back({ GL_FLOAT, count, GL_FALSE });
			m_Stride += VertexBufferElements::GetSizeofType(GL_FLOAT) * count;
		}
		else if constexpr (std::is_same_v<T, unsigned int>)
		{
			m_Elements.push_back({ GL_UNSIGNED_INT, count, GL_FALSE });
			m_Stride += VertexBufferElements::GetSizeofType(GL_UNSIGNED_INT) * count;
		}
		else if constexpr (std::is_same_v<T, unsigned char>)
		{
			m_Elements.push_back({ GL_UNSIGNED_BYTE, count, GL_TRUE });
			m_Stride += VertexBufferElements::GetSizeofType(GL_UNSIGNED_BYTE) * count;
		}
		else
		{
			static_assert(AlwaysFalse<T>::value, "Unsupported vertex attribute type");
		}
	}

	inline const std::vector<VertexBufferElements>& GetElements() const { return m_Elements; }
	inline unsigned int GetStride() const { return m_Stride; }
};
