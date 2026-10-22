#pragma once

#include <cmath>

#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"

namespace farm {

	struct Ray
	{
		glm::vec3 Origin;
		glm::vec3 Direction;
	};

	// Orbit camera around a ground target. Same view matrix for perspective and orthographic,
	// so switching projection is a single flag.
	class FarmCamera
	{
	public:
		glm::vec3 Target = glm::vec3(8.0f, 0.0f, 8.0f);
		float Yaw = 45.0f;        // degrees, rotation around Y
		float Pitch = 45.0f;      // degrees above the ground
		float Distance = 36.0f;      // far enough to see the whole 16x16 farm at the default FOV
		float FovDeg = 35.0f;
		float Aspect = 1024.0f / 720.0f;
		bool Orthographic = false;

		glm::vec3 Position() const
		{
			const float y = glm::radians(Yaw);
			const float p = glm::radians(Pitch);
			const glm::vec3 offset(std::cos(p) * std::sin(y), std::sin(p), std::cos(p) * std::cos(y));
			return Target + offset * Distance;
		}

		glm::mat4 View() const
		{
			return glm::lookAt(Position(), Target, glm::vec3(0.0f, 1.0f, 0.0f));
		}

		glm::mat4 Projection() const
		{
			if (Orthographic)
			{
				// Match the apparent size of the perspective view at the target
				const float halfH = Distance * std::tan(glm::radians(FovDeg) * 0.5f);
				const float halfW = halfH * Aspect;
				return glm::ortho(-halfW, halfW, -halfH, halfH, 0.1f, 200.0f);
			}
			return glm::perspective(glm::radians(FovDeg), Aspect, 0.1f, 200.0f);
		}

		// ndcX / ndcY in [-1, 1], +Y up. Works for both projections.
		Ray RayFromNDC(float ndcX, float ndcY) const
		{
			const glm::mat4 inv = glm::inverse(Projection() * View());

			glm::vec4 nearPoint = inv * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
			glm::vec4 farPoint = inv * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);

			const glm::vec3 p0 = glm::vec3(nearPoint) / nearPoint.w;
			const glm::vec3 p1 = glm::vec3(farPoint) / farPoint.w;

			return { p0, glm::normalize(p1 - p0) };
		}

		// Move the target on the ground plane, relative to where the camera is looking
		void Pan(float right, float forward)
		{
			const float y = glm::radians(Yaw);
			const glm::vec3 fwd(-std::sin(y), 0.0f, -std::cos(y));
			const glm::vec3 rgt(std::cos(y), 0.0f, -std::sin(y));
			Target += rgt * right + fwd * forward;
		}
	};

	inline bool IntersectPlaneY(const Ray& ray, float planeY, glm::vec3& hit)
	{
		if (std::fabs(ray.Direction.y) < 1e-6f)
			return false;

		const float t = (planeY - ray.Origin.y) / ray.Direction.y;
		if (t < 0.0f)
			return false;

		hit = ray.Origin + ray.Direction * t;
		return true;
	}

}
