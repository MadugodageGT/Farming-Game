// Unit tests for the parts of the game that need no window: farm rules, camera and tile picking.
// Build with -DFARM_BUILD_TESTS=ON, then run farm-tests (or `ctest` from the build folder).

#include <cmath>
#include <cstdio>

#include "game/FarmCamera.h"
#include "game/FarmGrid.h"

static int g_Failures = 0;

#define CHECK(condition) \
	do { if (!(condition)) { std::printf("FAIL line %d: %s\n", __LINE__, #condition); ++g_Failures; } } while (0)

static void TestGridRules()
{
	using namespace farm;

	FarmGrid g(16, 16);
	CHECK(!g.Plant(2, 2, CropType::Carrot));           // grass: cannot plant
	CHECK(g.Till(2, 2));
	CHECK(!g.Till(2, 2));                              // already tilled
	CHECK(g.Plant(2, 2, CropType::Carrot));
	CHECK(!g.Plant(2, 2, CropType::Tomato));           // occupied
	CHECK(g.Harvest(2, 2) == CropType::None);          // not ripe yet

	g.Update(7.5f);
	CHECK(std::fabs(FarmGrid::GrowthFraction(g.At(2, 2)) - 0.5f) < 1e-5f);

	g.Update(100.0f);                                  // growth stops at ripe
	CHECK(FarmGrid::IsRipe(g.At(2, 2)));
	CHECK(g.At(2, 2).Growth <= GetCropInfo(CropType::Carrot).GrowSeconds + 1e-4f);

	CHECK(g.Harvest(2, 2) == CropType::Carrot);
	CHECK(g.At(2, 2).State == TileState::Tilled);      // soil stays tilled for replanting

	CHECK(!g.InBounds(-1, 0) && !g.InBounds(16, 0) && !g.InBounds(0, 16));
	CHECK(g.Harvest(99, 99) == CropType::None);        // out of bounds is safe
}

// Project every tile centre to the screen, cast a ray back through that point and
// check we land on the same tile. Covers both projections and several camera angles.
static void TestPickingRoundTrip()
{
	using namespace farm;

	struct Config { float yaw, pitch, distance; bool ortho; float aspect; };
	const Config configs[] =
	{
		{ 45, 45, 20, false, 1024.0f / 720.0f }, { 45, 45, 20, true, 1024.0f / 720.0f },
		{ 0, 60, 14, false, 1.0f }, { 200, 30, 30, true, 16.0f / 9.0f }, { 315, 80, 8, false, 1.5f },
	};

	for (const Config& c : configs)
	{
		FarmCamera cam;
		cam.Yaw = c.yaw; cam.Pitch = c.pitch; cam.Distance = c.distance;
		cam.Orthographic = c.ortho; cam.Aspect = c.aspect;
		const glm::mat4 vp = cam.Projection() * cam.View();

		int tested = 0;
		for (int z = 0; z < 16; ++z)
		{
			for (int x = 0; x < 16; ++x)
			{
				const glm::vec4 clip = vp * glm::vec4(x + 0.5f, 0.0f, z + 0.5f, 1.0f);
				if (clip.w <= 0.0f) continue;
				const float nx = clip.x / clip.w, ny = clip.y / clip.w;
				if (std::fabs(nx) > 1.0f || std::fabs(ny) > 1.0f) continue; // off screen
				++tested;

				glm::vec3 hit;
				const bool ok = IntersectPlaneY(cam.RayFromNDC(nx, ny), 0.0f, hit);
				CHECK(ok);
				CHECK(static_cast<int>(std::floor(hit.x)) == x);
				CHECK(static_cast<int>(std::floor(hit.z)) == z);
			}
		}
		CHECK(tested > 0);
	}
}

// The default camera should show the whole 16x16 farm at the default window shape
static void TestDefaultViewShowsWholeFarm()
{
	using namespace farm;

	FarmCamera cam;
	cam.Aspect = 1280.0f / 720.0f;
	cam.Target = glm::vec3(8.0f, 0.0f, 8.0f);
	const glm::mat4 vp = cam.Projection() * cam.View();

	for (int z = 0; z <= 16; z += 16)
	{
		for (int x = 0; x <= 16; x += 16)
		{
			const glm::vec4 clip = vp * glm::vec4(static_cast<float>(x), 0.0f, static_cast<float>(z), 1.0f);
			CHECK(clip.w > 0.0f);
			CHECK(std::fabs(clip.x / clip.w) < 1.0f);
			CHECK(std::fabs(clip.y / clip.w) < 1.0f);
		}
	}
}

static void TestPanDirection()
{
	using namespace farm;

	FarmCamera cam;
	cam.Yaw = 0.0f; // camera sits on +Z looking toward -Z
	cam.Target = glm::vec3(8, 0, 8);
	cam.Pan(0.0f, 1.0f);
	CHECK(cam.Target.z < 8.0f && std::fabs(cam.Target.x - 8.0f) < 1e-5f); // forward = away from the camera

	cam.Target = glm::vec3(8, 0, 8);
	cam.Pan(1.0f, 0.0f);
	CHECK(cam.Target.x > 8.0f);                                           // right = +X when looking down -Z

	glm::vec3 hit;
	const Ray skyRay{ glm::vec3(0, 1, 0), glm::vec3(0, 1, 0) };
	CHECK(!IntersectPlaneY(skyRay, 0.0f, hit));                           // a ray into the sky hits no tile
}

int main()
{
	TestGridRules();
	TestPickingRoundTrip();
	TestDefaultViewShowsWholeFarm();
	TestPanDirection();

	if (g_Failures == 0)
		std::printf("all checks passed\n");
	else
		std::printf("%d check(s) FAILED\n", g_Failures);
	return g_Failures == 0 ? 0 : 1;
}
