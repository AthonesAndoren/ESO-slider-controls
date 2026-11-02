#include "../src/BodyModel.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Athones;

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

int main()
{
	const auto cfg = BodyConfig::Default();

	// Defaults: slider morphs are zero, type morphs are equal thirds.
	auto st = BodyState::Default(cfg);
	auto m = ComputeMorphs(cfg, st);
	assert(Near(m["Athones_Torso"], 0.0f));
	assert(Near(m["Athones_Muscular"], 1.0f / 3));

	// Extremes map to +/- scale.
	st.sliders["chest"] = 1.0f;
	st.sliders["gut"] = 0.0f;
	m = ComputeMorphs(cfg, st);
	assert(Near(m["Athones_Chest"], 1.0f));
	assert(Near(m["Athones_Gut"], -1.0f));

	// Out-of-range slider values are clamped.
	st.sliders["chest"] = 5.0f;
	assert(Near(ComputeMorphs(cfg, st)["Athones_Chest"], 1.0f));

	// Height scale range.
	assert(Near(HeightToScale(cfg, 0.0f), 0.95f));
	assert(Near(HeightToScale(cfg, 0.5f), 1.0f));
	assert(Near(HeightToScale(cfg, 1.0f), 1.05f));

	// Randomize stays valid across many seeds.
	std::mt19937 rng(12345);
	for (int i = 0; i < 1000; ++i) {
		auto r = Randomize(cfg, rng);
		assert(r.type.muscular >= -1e-6f && r.type.large >= -1e-6f && r.type.thin >= -1e-6f);
		assert(Near(r.type.muscular + r.type.large + r.type.thin, 1.0f));
		assert(r.height >= 0 && r.height <= 1);
		for (const auto& [id, v] : r.sliders) {
			assert(v >= 0 && v <= 1);
		}
	}

	// Serialize round trip.
	auto orig = Randomize(cfg, rng);
	auto back = Deserialize(cfg, Serialize(orig));
	assert(Near(back.type.muscular, orig.type.muscular));
	assert(Near(back.type.large, orig.type.large));
	assert(Near(back.type.thin, orig.type.thin));
	assert(Near(back.height, orig.height));
	for (const auto& [id, v] : orig.sliders) {
		assert(Near(back.sliders[id], v));
	}

	// Locks: locked rows survive RandomizeUnlocked.
	auto lk = BodyState::Default(cfg);
	lk.height = 0.123f;
	lk.skin = 7;
	lk.sliders["gut"] = 0.9f;
	lk.locks.height = true;
	lk.locks.skin = true;
	lk.locks.sliders["gut"] = true;
	for (int i = 0; i < 100; ++i) {
		RandomizeUnlocked(cfg, lk, rng);
		assert(Near(lk.height, 0.123f) && lk.skin == 7 && Near(lk.sliders["gut"], 0.9f));
		assert(lk.skin >= 0 && lk.skin < kSkinColorCount);
	}

	// Skin and marking round trip.
	orig.skin = 5;
	orig.marking = 0.25f;
	back = Deserialize(cfg, Serialize(orig));
	assert(back.skin == 5 && Near(back.marking, 0.25f));

	// Garbage input: unknown keys ignored, bad numbers keep defaults, clamped.
	auto g = Deserialize(cfg, "bogus=1\nheight=abc\nslider.torso=9\nslider.nope=1\ntype=0,0,0\nnoequals\n");
	assert(Near(g.height, 0.5f));
	assert(Near(g.sliders["torso"], 1.0f));
	assert(g.sliders.count("nope") == 0);
	assert(Near(g.type.muscular, 1.0f / 3));

	std::puts("all model tests passed");
	return 0;
}
