#pragma once

#include <string>

#include "engine/GLDebug.h"

class Texture
{
private:
	unsigned int m_RendererID;
	std::string m_FilePath;
	unsigned char* m_LocalBuffer;
	int m_Width, m_Height, m_BPP;

	void Upload(const unsigned char* pixels, GLenum wrap);

public:
	// Load from an image file (png, jpg, ...)
	Texture(const std::string& path);

	// Decode an image that is already in memory, for example one embedded in a .glb
	Texture(const unsigned char* encodedData, int size);
	~Texture();

	Texture(const Texture&) = delete;
	Texture& operator=(const Texture&) = delete;

	void Bind(unsigned int slot = 0) const;
	void Unbind() const;

	inline int GetWidth() const { return m_Width; }
	inline int GetHeight() const { return m_Height; }
};
