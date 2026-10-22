#pragma once

#include "engine/GLDebug.h"
#include "engine/VertexArray.h"
#include "engine/IndexBuffer.h"
#include "engine/Shader.h"

class Renderer
{
public:
	void Clear() const;
	void Draw(const VertexArray& va, const IndexBuffer& ib, const Shader& shader) const;
};
