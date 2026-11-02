#pragma once
// Body-type triangle picker math. No game dependencies, so it is unit-testable.
//
// Triangle corners (normalized UI space, y grows downward):
//   Muscular = top, Large = bottom-left, Thin = bottom-right.
// A cursor position maps to barycentric weights (muscular, large, thin), sum = 1.
// Each weight drives one morph set.

#include <algorithm>
#include <array>

namespace Athones
{
	struct Vec2
	{
		float x{ 0.0f };
		float y{ 0.0f };
	};

	struct BodyWeights
	{
		float muscular{ 1.0f / 3.0f };
		float large{ 1.0f / 3.0f };
		float thin{ 1.0f / 3.0f };
	};

	struct Triangle
	{
		Vec2 muscular{ 0.5f, 0.0f };
		Vec2 large{ 0.0f, 1.0f };
		Vec2 thin{ 1.0f, 1.0f };
	};

	// Cursor outside the triangle: negative weights are clamped to 0 and the
	// rest renormalized. Result is continuous and always valid.
	inline BodyWeights ToWeights(const Triangle& t, Vec2 p)
	{
		const float det = (t.large.y - t.thin.y) * (t.muscular.x - t.thin.x) +
		                  (t.thin.x - t.large.x) * (t.muscular.y - t.thin.y);
		if (det == 0.0f) {
			return {};
		}

		float a = ((t.large.y - t.thin.y) * (p.x - t.thin.x) +
					  (t.thin.x - t.large.x) * (p.y - t.thin.y)) / det;
		float b = ((t.thin.y - t.muscular.y) * (p.x - t.thin.x) +
					  (t.muscular.x - t.thin.x) * (p.y - t.thin.y)) / det;
		float c = 1.0f - a - b;

		a = std::max(a, 0.0f);
		b = std::max(b, 0.0f);
		c = std::max(c, 0.0f);

		const float sum = a + b + c;
		if (sum <= 0.0f) {
			return {};
		}
		return { a / sum, b / sum, c / sum };
	}

	// Inverse: weights back to cursor position (for restoring saved presets).
	inline Vec2 ToPosition(const Triangle& t, const BodyWeights& w)
	{
		return {
			w.muscular * t.muscular.x + w.large * t.large.x + w.thin * t.thin.x,
			w.muscular * t.muscular.y + w.large * t.large.y + w.thin * t.thin.y
		};
	}
}
