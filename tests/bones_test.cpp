#include "../src/BodyBones.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Athones;

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

static float Get(const std::vector<BoneScale>& v, const char* node)
{
	for (const auto& b : v) {
		if (b.node == node) {
			return b.scale;
		}
	}
	assert(false && "node missing");
	return 0;
}

int main()
{
	const auto cfg = BodyConfig::Default();

	// Default state is neutral.
	auto st = BodyState::Default(cfg);
	for (const auto& b : ComputeBoneScales(cfg, st)) {
		assert(Near(b.scale, 1.0f));
	}

	// Muscular corner: bigger arms and chest.
	st.type = { 1, 0, 0 };
	auto m = ComputeBoneScales(cfg, st);
	assert(Get(m, bones::kLUpperArm) > 1.05f);
	assert(Get(m, bones::kSpine2) > 1.0f);

	// Thin corner: smaller everything.
	st.type = { 0, 0, 1 };
	auto t = ComputeBoneScales(cfg, st);
	assert(Get(t, bones::kSpine2) < 1.0f);
	assert(Get(t, bones::kLThigh) < 1.0f);

	// Neck counter-scale cancels the spine chain (head size unchanged).
	st.type = { 0.2f, 0.5f, 0.3f };
	st.sliders["chest"] = 0.9f;
	st.sliders["gut"] = 0.1f;
	auto c = ComputeBoneScales(cfg, st);
	assert(Near(Get(c, bones::kNeck) * Get(c, bones::kSpine0) * Get(c, bones::kSpine1) * Get(c, bones::kSpine2), 1.0f));

	// Height drives the root node.
	st = BodyState::Default(cfg);
	st.height = 1.0f;
	assert(Near(Get(ComputeBoneScales(cfg, st), bones::kRoot), 1.05f));
	st.height = 0.0f;
	assert(Near(Get(ComputeBoneScales(cfg, st), bones::kRoot), 0.95f));

	// Extreme sliders stay inside the clamp.
	st = BodyState::Default(cfg);
	for (auto& [id, v] : st.sliders) {
		v = 1.0f;
	}
	for (const auto& b : ComputeBoneScales(cfg, st)) {
		assert(b.scale > 0.0f && b.scale < 2.0f);
	}

	std::puts("all bones tests passed");
	return 0;
}
