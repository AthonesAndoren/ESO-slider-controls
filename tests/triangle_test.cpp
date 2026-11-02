#include "../src/BodyTriangle.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Athones;

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

int main()
{
	Triangle t;

	// Corners give pure weights.
	auto m = ToWeights(t, t.muscular);
	assert(Near(m.muscular, 1) && Near(m.large, 0) && Near(m.thin, 0));
	auto l = ToWeights(t, t.large);
	assert(Near(l.large, 1) && Near(l.muscular, 0) && Near(l.thin, 0));
	auto n = ToWeights(t, t.thin);
	assert(Near(n.thin, 1) && Near(n.muscular, 0) && Near(n.large, 0));

	// Centroid gives equal thirds.
	auto c = ToWeights(t, { 0.5f, 2.0f / 3.0f });
	assert(Near(c.muscular, 1.0f / 3) && Near(c.large, 1.0f / 3) && Near(c.thin, 1.0f / 3));

	// Outside points stay valid: non-negative, sum 1.
	for (float x = -1; x <= 2; x += 0.25f) {
		for (float y = -1; y <= 2; y += 0.25f) {
			auto w = ToWeights(t, { x, y });
			assert(w.muscular >= 0 && w.large >= 0 && w.thin >= 0);
			assert(Near(w.muscular + w.large + w.thin, 1));
		}
	}

	// Round trip for inside points.
	Vec2 p{ 0.4f, 0.7f };
	auto back = ToPosition(t, ToWeights(t, p));
	assert(Near(back.x, p.x) && Near(back.y, p.y));

	std::puts("all triangle tests passed");
	return 0;
}
