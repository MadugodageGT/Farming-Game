#pragma once

#include <string>

#include "glm/glm.hpp"

#include "engine/IndexBuffer.h"
#include "engine/Renderer.h"
#include "engine/Shader.h"
#include "engine/VertexArray.h"
#include "engine/VertexBuffer.h"
#include "engine/VertexBufferLayout.h"

#include "game/FarmCamera.h"
#include "game/FarmGrid.h"
#include "game/Input.h"

// The whole game: state, update, drawing and the ImGui panel.
// Needs a current OpenGL context when it is created and destroyed.
class FarmGame
{
public:
	FarmGame();

	void Update(const FrameInput& input);
	void Render();
	void OnImGui();

private:
	enum class Tool { Hoe, Plant, Harvest };

	bool PickTile(float ndcX, float ndcY, int& tileX, int& tileZ) const;
	void UseTool(int tileX, int tileZ);
	void SellAll();
	void DrawCube(const glm::vec3& center, const glm::vec3& size, const glm::vec3& color);

	Renderer m_Renderer;
	Shader m_Shader;

	VertexArray m_VA;
	VertexBuffer m_VB;
	IndexBuffer m_IB;

	farm::FarmCamera m_Camera;
	farm::FarmGrid m_Grid;
	glm::mat4 m_ViewProj = glm::mat4(1.0f);

	Tool m_Tool = Tool::Hoe;
	farm::CropType m_SelectedCrop = farm::CropType::Carrot;

	int m_HoverX = -1;
	int m_HoverZ = -1;

	int m_Gold = 50;
	int m_Inventory[static_cast<int>(farm::CropType::Count)] = {};
	float m_GameSpeed = 1.0f;
	std::string m_Message;
};
