#pragma once

#include <vector>
#include <algorithm>
#include <cstdint>

namespace farm {

	enum class TileState : uint8_t { Grass, Tilled, Planted };

	enum class CropType : uint8_t { None, Carrot, Tomato, Pumpkin, Count };

	struct CropInfo
	{
		const char* Name;
		int SeedCost;
		int SellPrice;
		float GrowSeconds;
		float Color[3];
	};

	inline const CropInfo& GetCropInfo(CropType type)
	{
		static const CropInfo table[] =
		{
			{ "None",      0,  0,  0.0f, { 0.0f,  0.0f,  0.0f } },
			{ "Carrot",    5, 12, 15.0f, { 0.95f, 0.50f, 0.10f } },
			{ "Tomato",   10, 26, 30.0f, { 0.85f, 0.12f, 0.12f } },
			{ "Pumpkin",  20, 60, 60.0f, { 0.95f, 0.65f, 0.05f } },
		};
		return table[static_cast<int>(type)];
	}

	struct Tile
	{
		TileState State = TileState::Grass;
		CropType Crop = CropType::None;
		float Growth = 0.0f; // seconds since planted
	};

	// Pure game state: no OpenGL, no GLFW. Rows run along Z, columns along X.
	class FarmGrid
	{
	public:
		FarmGrid(int width, int height)
			: m_Width(width), m_Height(height), m_Tiles(static_cast<size_t>(width) * height) {}

		int Width() const { return m_Width; }
		int Height() const { return m_Height; }

		bool InBounds(int x, int z) const { return x >= 0 && z >= 0 && x < m_Width && z < m_Height; }

		Tile& At(int x, int z) { return m_Tiles[static_cast<size_t>(z) * m_Width + x]; }
		const Tile& At(int x, int z) const { return m_Tiles[static_cast<size_t>(z) * m_Width + x]; }

		void Update(float dt)
		{
			for (Tile& tile : m_Tiles)
			{
				if (tile.State != TileState::Planted)
					continue;

				const float total = GetCropInfo(tile.Crop).GrowSeconds;
				tile.Growth = std::min(tile.Growth + dt, total);
			}
		}

		static float GrowthFraction(const Tile& tile)
		{
			if (tile.State != TileState::Planted)
				return 0.0f;
			return tile.Growth / GetCropInfo(tile.Crop).GrowSeconds;
		}

		static bool IsRipe(const Tile& tile) { return GrowthFraction(tile) >= 1.0f; }

		bool Till(int x, int z)
		{
			if (!InBounds(x, z)) return false;
			Tile& tile = At(x, z);
			if (tile.State != TileState::Grass) return false;
			tile.State = TileState::Tilled;
			return true;
		}

		bool Plant(int x, int z, CropType crop)
		{
			if (!InBounds(x, z) || crop == CropType::None) return false;
			Tile& tile = At(x, z);
			if (tile.State != TileState::Tilled) return false;
			tile.State = TileState::Planted;
			tile.Crop = crop;
			tile.Growth = 0.0f;
			return true;
		}

		// Returns the harvested crop, or None if nothing was ripe
		CropType Harvest(int x, int z)
		{
			if (!InBounds(x, z)) return CropType::None;
			Tile& tile = At(x, z);
			if (tile.State != TileState::Planted || !IsRipe(tile)) return CropType::None;

			const CropType crop = tile.Crop;
			tile.State = TileState::Tilled;
			tile.Crop = CropType::None;
			tile.Growth = 0.0f;
			return crop;
		}

	private:
		int m_Width;
		int m_Height;
		std::vector<Tile> m_Tiles;
	};

}
