#include "game/FarmGame.h"

#include <array>
#include <cmath>
#include <cstdio>

#include "glm/gtc/matrix_transform.hpp"
#include "imgui/imgui.h"

#include "engine/Paths.h"

namespace
{
	// position (3) + normal (3), 4 vertices per face so every face has a flat normal
	const float s_CubeVertices[] =
	{
		// +Z
		-0.5f,-0.5f, 0.5f,  0.0f, 0.0f, 1.0f,
		 0.5f,-0.5f, 0.5f,  0.0f, 0.0f, 1.0f,
		 0.5f, 0.5f, 0.5f,  0.0f, 0.0f, 1.0f,
		-0.5f, 0.5f, 0.5f,  0.0f, 0.0f, 1.0f,
		// -Z
		 0.5f,-0.5f,-0.5f,  0.0f, 0.0f,-1.0f,
		-0.5f,-0.5f,-0.5f,  0.0f, 0.0f,-1.0f,
		-0.5f, 0.5f,-0.5f,  0.0f, 0.0f,-1.0f,
		 0.5f, 0.5f,-0.5f,  0.0f, 0.0f,-1.0f,
		// -X
		-0.5f,-0.5f,-0.5f, -1.0f, 0.0f, 0.0f,
		-0.5f,-0.5f, 0.5f, -1.0f, 0.0f, 0.0f,
		-0.5f, 0.5f, 0.5f, -1.0f, 0.0f, 0.0f,
		-0.5f, 0.5f,-0.5f, -1.0f, 0.0f, 0.0f,
		// +X
		 0.5f,-0.5f, 0.5f,  1.0f, 0.0f, 0.0f,
		 0.5f,-0.5f,-0.5f,  1.0f, 0.0f, 0.0f,
		 0.5f, 0.5f,-0.5f,  1.0f, 0.0f, 0.0f,
		 0.5f, 0.5f, 0.5f,  1.0f, 0.0f, 0.0f,
		// +Y
		-0.5f, 0.5f, 0.5f,  0.0f, 1.0f, 0.0f,
		 0.5f, 0.5f, 0.5f,  0.0f, 1.0f, 0.0f,
		 0.5f, 0.5f,-0.5f,  0.0f, 1.0f, 0.0f,
		-0.5f, 0.5f,-0.5f,  0.0f, 1.0f, 0.0f,
		// -Y
		-0.5f,-0.5f,-0.5f,  0.0f,-1.0f, 0.0f,
		 0.5f,-0.5f,-0.5f,  0.0f,-1.0f, 0.0f,
		 0.5f,-0.5f, 0.5f,  0.0f,-1.0f, 0.0f,
		-0.5f,-0.5f, 0.5f,  0.0f,-1.0f, 0.0f,
	};

	const std::array<unsigned int, 36> s_CubeIndices = []()
	{
		std::array<unsigned int, 36> indices{};
		for (unsigned int face = 0; face < 6; ++face)
		{
			const unsigned int v = face * 4;
			const unsigned int i = face * 6;
			indices[i + 0] = v + 0;
			indices[i + 1] = v + 1;
			indices[i + 2] = v + 2;
			indices[i + 3] = v + 2;
			indices[i + 4] = v + 3;
			indices[i + 5] = v + 0;
		}
		return indices;
	}();

	const int GridWidth = 16;
	const int GridHeight = 16;
}

FarmGame::FarmGame()
	: m_Shader(Paths::Asset("shaders/Farm.shader")),
	m_VB(s_CubeVertices, sizeof(s_CubeVertices)),
	m_IB(s_CubeIndices.data(), static_cast<unsigned int>(s_CubeIndices.size())),
	m_Grid(GridWidth, GridHeight)
{
	VertexBufferLayout layout;
	layout.Push<float>(3); // position
	layout.Push<float>(3); // normal
	m_VA.AddBuffer(m_VB, layout);

	m_Camera.Target = glm::vec3(GridWidth * 0.5f, 0.0f, GridHeight * 0.5f);

	m_Message = "Hoe the grass, plant a seed, wait, harvest, sell.";
}

void FarmGame::Update(const FrameInput& in)
{
	m_Camera.Aspect = in.aspect;

	// ---- camera
	const float panSpeed = 0.25f * m_Camera.Distance * in.dt;
	m_Camera.Pan(in.panRight * panSpeed, in.panForward * panSpeed);
	m_Camera.Yaw += in.rotate * 90.0f * in.dt;

	const float zoom = glm::clamp(in.zoomKeys * 1.5f * in.dt + in.scroll * 0.1f, -0.5f, 0.5f);
	m_Camera.Distance = glm::clamp(m_Camera.Distance * (1.0f - zoom), 6.0f, 60.0f);

	if (in.orbitHeld)
	{
		m_Camera.Yaw -= in.orbitDeltaX * 0.3f;
		m_Camera.Pitch = glm::clamp(m_Camera.Pitch + in.orbitDeltaY * 0.3f, 15.0f, 85.0f);
	}

	m_Camera.Target.x = glm::clamp(m_Camera.Target.x, 0.0f, static_cast<float>(m_Grid.Width()));
	m_Camera.Target.z = glm::clamp(m_Camera.Target.z, 0.0f, static_cast<float>(m_Grid.Height()));

	// ---- tool and seed selection
	switch (in.toolSelect)
	{
	case 1: m_Tool = Tool::Hoe; break;
	case 2: m_Tool = Tool::Plant; break;
	case 3: m_Tool = Tool::Harvest; break;
	}

	if (in.cycleSeed)
	{
		// Carrot -> Tomato -> Pumpkin -> Carrot
		int next = static_cast<int>(m_SelectedCrop) + 1;
		if (next >= static_cast<int>(farm::CropType::Count)) next = 1;
		m_SelectedCrop = static_cast<farm::CropType>(next);
	}

	// ---- hovered tile and clicks
	m_HoverX = m_HoverZ = -1;
	if (!in.pointerOverUI)
	{
		int tx, tz;
		if (PickTile(in.pointerNdcX, in.pointerNdcY, tx, tz))
		{
			m_HoverX = tx;
			m_HoverZ = tz;

			if (in.usePressed)
				UseTool(tx, tz);
		}
	}

	// ---- world
	m_Grid.Update(in.dt * m_GameSpeed);
}

bool FarmGame::PickTile(float ndcX, float ndcY, int& tileX, int& tileZ) const
{
	const farm::Ray ray = m_Camera.RayFromNDC(ndcX, ndcY);

	glm::vec3 hit;
	if (!farm::IntersectPlaneY(ray, 0.0f, hit)) // top of the tiles is y = 0
		return false;

	const int x = static_cast<int>(std::floor(hit.x));
	const int z = static_cast<int>(std::floor(hit.z));
	if (!m_Grid.InBounds(x, z))
		return false;

	tileX = x;
	tileZ = z;
	return true;
}

void FarmGame::DrawCube(const glm::vec3& center, const glm::vec3& size, const glm::vec3& color)
{
	glm::mat4 model = glm::translate(glm::mat4(1.0f), center);
	model = glm::scale(model, size);

	m_Shader.setUniformMat4f("u_MVP", m_ViewProj * model);
	m_Shader.setUniformMat4f("u_Model", model);
	m_Shader.setUniform4f("u_Color", color.r, color.g, color.b, 1.0f);

	m_Renderer.Draw(m_VA, m_IB, m_Shader);
}

void FarmGame::Render()
{
	GLCall(glClearColor(0.53f, 0.81f, 0.92f, 1.0f));
	m_Renderer.Clear();
	GLCall(glEnable(GL_DEPTH_TEST));

	m_ViewProj = m_Camera.Projection() * m_Camera.View();

	m_Shader.Bind();
	m_Shader.setUniform4f("u_LightDir", -0.4f, -1.0f, -0.3f, 0.0f);

	// Dark slab under the tiles, visible through the small gaps as grid lines
	DrawCube(
		glm::vec3(m_Grid.Width() * 0.5f, -0.3f, m_Grid.Height() * 0.5f),
		glm::vec3(m_Grid.Width() + 0.3f, 0.3f, m_Grid.Height() + 0.3f),
		glm::vec3(0.25f, 0.17f, 0.10f));

	const glm::vec3 soil(0.42f, 0.28f, 0.17f);
	const glm::vec3 grassA(0.36f, 0.62f, 0.28f);
	const glm::vec3 grassB(0.40f, 0.66f, 0.31f);
	const glm::vec3 unripe(0.30f, 0.70f, 0.20f);

	for (int z = 0; z < m_Grid.Height(); ++z)
	{
		for (int x = 0; x < m_Grid.Width(); ++x)
		{
			const farm::Tile& tile = m_Grid.At(x, z);

			glm::vec3 color = (tile.State == farm::TileState::Grass)
				? (((x + z) % 2 == 0) ? grassA : grassB)
				: soil;

			if (x == m_HoverX && z == m_HoverZ)
				color = glm::mix(color, glm::vec3(1.0f), 0.35f);

			// tile top is at y = 0
			DrawCube(glm::vec3(x + 0.5f, -0.1f, z + 0.5f), glm::vec3(0.96f, 0.2f, 0.96f), color);

			if (tile.State == farm::TileState::Planted)
			{
				const farm::CropInfo& info = farm::GetCropInfo(tile.Crop);
				const float f = glm::clamp(farm::FarmGrid::GrowthFraction(tile), 0.0f, 1.0f);

				const float height = 0.1f + 0.5f * f;
				const float width = 0.25f + 0.2f * f;
				const glm::vec3 ripe(info.Color[0], info.Color[1], info.Color[2]);

				DrawCube(
					glm::vec3(x + 0.5f, height * 0.5f, z + 0.5f),
					glm::vec3(width, height, width),
					glm::mix(unripe, ripe, f));
			}
		}
	}
}

void FarmGame::UseTool(int tileX, int tileZ)
{
	switch (m_Tool)
	{
	case Tool::Hoe:
		m_Message = m_Grid.Till(tileX, tileZ) ? "Tilled the soil." : "Only grass can be tilled.";
		break;

	case Tool::Plant:
	{
		const farm::CropInfo& info = farm::GetCropInfo(m_SelectedCrop);
		if (m_Gold < info.SeedCost)
		{
			m_Message = "Not enough gold for that seed.";
		}
		else if (m_Grid.Plant(tileX, tileZ, m_SelectedCrop))
		{
			m_Gold -= info.SeedCost;
			m_Message = std::string("Planted ") + info.Name + ".";
		}
		else
		{
			m_Message = "You can only plant on tilled, empty soil.";
		}
		break;
	}

	case Tool::Harvest:
	{
		const farm::CropType crop = m_Grid.Harvest(tileX, tileZ);
		if (crop != farm::CropType::None)
		{
			++m_Inventory[static_cast<int>(crop)];
			m_Message = std::string("Harvested ") + farm::GetCropInfo(crop).Name + ".";
		}
		else
		{
			m_Message = "Nothing ripe here.";
		}
		break;
	}
	}
}

void FarmGame::SellAll()
{
	int earned = 0;
	for (int i = 1; i < static_cast<int>(farm::CropType::Count); ++i)
	{
		earned += m_Inventory[i] * farm::GetCropInfo(static_cast<farm::CropType>(i)).SellPrice;
		m_Inventory[i] = 0;
	}
	m_Gold += earned;
	m_Message = "Sold crops for " + std::to_string(earned) + " gold.";
}

void FarmGame::OnImGui()
{
	// Auto-size to the content and wrap long text at a fixed width, so the panel looks the same on every frame
	ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
	ImGui::Begin("Farm", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::PushTextWrapPos(300.0f);

	ImGui::Text("Gold: %d", m_Gold);
	ImGui::Text("%s", m_Message.c_str());
	ImGui::Separator();

	ImGui::Text("Tool (1 / 2 / 3)");
	int tool = static_cast<int>(m_Tool);
	ImGui::RadioButton("Hoe", &tool, 0); ImGui::SameLine();
	ImGui::RadioButton("Plant", &tool, 1); ImGui::SameLine();
	ImGui::RadioButton("Harvest", &tool, 2);
	m_Tool = static_cast<Tool>(tool);

	ImGui::Text("Seed (C to cycle)");
	for (int i = 1; i < static_cast<int>(farm::CropType::Count); ++i)
	{
		const farm::CropInfo& info = farm::GetCropInfo(static_cast<farm::CropType>(i));
		char label[64];
		snprintf(label, sizeof(label), "%s  (%dg, %.0fs)", info.Name, info.SeedCost, info.GrowSeconds);

		int selected = static_cast<int>(m_SelectedCrop);
		if (ImGui::RadioButton(label, &selected, i))
			m_SelectedCrop = static_cast<farm::CropType>(selected);
	}

	ImGui::Separator();
	ImGui::Text("Inventory");
	for (int i = 1; i < static_cast<int>(farm::CropType::Count); ++i)
		ImGui::Text("%s x%d", farm::GetCropInfo(static_cast<farm::CropType>(i)).Name, m_Inventory[i]);
	if (ImGui::Button("Sell all"))
		SellAll();

	ImGui::Separator();
	ImGui::Text("Camera");
	ImGui::Checkbox("Orthographic", &m_Camera.Orthographic);
	ImGui::SliderFloat("FOV", &m_Camera.FovDeg, 20.0f, 70.0f);
	ImGui::SliderFloat("Pitch", &m_Camera.Pitch, 15.0f, 85.0f);
	ImGui::SliderFloat("Game speed", &m_GameSpeed, 0.0f, 20.0f);
	ImGui::Text("WASD pan, Q/E rotate, Z/X or wheel zoom, right-drag orbit, left-click use tool");

	if (m_HoverX >= 0)
		ImGui::Text("Hover tile: %d, %d", m_HoverX, m_HoverZ);

	ImGui::PopTextWrapPos();
	ImGui::End();
}
