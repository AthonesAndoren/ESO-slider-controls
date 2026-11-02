#pragma once
// Body customization data model. No game dependencies, unit-testable.
//
// Flow: UI edits BodyState -> ComputeMorphs() turns it into morph name/value
// pairs -> a morph applier (RaceMenu/SKEE, added in a later step) writes them
// to the actor. Morph names below are placeholders: they must match the
// BodySlide sliders of the body mod in use (CBBE, 3BA, ...).

#include "BodyTriangle.h"

#include <algorithm>
#include <iomanip>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace Athones
{
	struct MorphBinding
	{
		std::string morph;
		float scale{ 1.0f };  // morph value at slider extremes (+scale at 1.0, -scale at 0.0)
	};

	struct SliderDef
	{
		std::string id;
		std::string label;
		std::string section;
		float def{ 0.5f };
		std::vector<MorphBinding> morphs;
	};

	struct BodyConfig
	{
		// Morphs driven by the Muscular / Large / Thin triangle weights.
		std::array<std::string, 3> typeMorphs{ "Athones_Muscular", "Athones_Large", "Athones_Thin" };
		float heightMinScale{ 0.95f };
		float heightMaxScale{ 1.05f };
		std::vector<SliderDef> sliders;

		static BodyConfig Default()
		{
			BodyConfig c;
			c.sliders = {
				{ "torso", "Torso Size", "Upper Body", 0.5f, { { "Athones_Torso", 1.0f } } },
				{ "chest", "Chest Size", "Upper Body", 0.5f, { { "Athones_Chest", 1.0f } } },
				{ "gut", "Gut Size", "Upper Body", 0.5f, { { "Athones_Gut", 1.0f } } },
				{ "waist", "Waist Size", "Upper Body", 0.5f, { { "Athones_Waist", 1.0f } } },
			};
			return c;
		}
	};

	using MorphMap = std::map<std::string, float>;

	inline constexpr int kSkinColorCount = 12;

	// Locked rows are skipped by Randomize, like the padlock icons in the ESO menu.
	struct BodyLocks
	{
		bool type{ false };
		bool height{ false };
		bool skin{ false };
		bool marking{ false };
		std::map<std::string, bool> sliders;
	};

	struct BodyState
	{
		BodyWeights type;
		float height{ 0.5f };   // 0..1, UI slider
		int skin{ 0 };          // index into the skin palette, 0..kSkinColorCount-1
		float marking{ 0.0f };  // 0..1, body marking intensity
		std::map<std::string, float> sliders;
		BodyLocks locks;

		static BodyState Default(const BodyConfig& a_config)
		{
			BodyState s;
			for (const auto& d : a_config.sliders) {
				s.sliders[d.id] = d.def;
			}
			return s;
		}
	};

	inline float Clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }

	inline float HeightToScale(const BodyConfig& a_config, float a_height)
	{
		const float h = Clamp01(a_height);
		return a_config.heightMinScale + h * (a_config.heightMaxScale - a_config.heightMinScale);
	}

	// Slider 0..1 maps to -scale..+scale, so the 0.5 default adds nothing.
	inline MorphMap ComputeMorphs(const BodyConfig& a_config, const BodyState& a_state)
	{
		MorphMap out;
		out[a_config.typeMorphs[0]] = a_state.type.muscular;
		out[a_config.typeMorphs[1]] = a_state.type.large;
		out[a_config.typeMorphs[2]] = a_state.type.thin;

		for (const auto& d : a_config.sliders) {
			const auto it = a_state.sliders.find(d.id);
			const float v = Clamp01(it != a_state.sliders.end() ? it->second : d.def);
			const float signedValue = (v - 0.5f) * 2.0f;
			for (const auto& b : d.morphs) {
				out[b.morph] += signedValue * b.scale;
			}
		}
		return out;
	}

	template <class RNG>
	inline BodyState Randomize(const BodyConfig& a_config, RNG& a_rng)
	{
		std::uniform_real_distribution<float> dist(0.0f, 1.0f);
		BodyState s = BodyState::Default(a_config);

		// Uniform point in the triangle: fold the unit square over the diagonal.
		float u = dist(a_rng);
		float v = dist(a_rng);
		if (u + v > 1.0f) {
			u = 1.0f - u;
			v = 1.0f - v;
		}
		s.type = { 1.0f - u - v, u, v };

		s.height = dist(a_rng);
		s.skin = std::min(static_cast<int>(dist(a_rng) * kSkinColorCount), kSkinColorCount - 1);
		s.marking = dist(a_rng);
		for (const auto& d : a_config.sliders) {
			s.sliders[d.id] = dist(a_rng);
		}
		return s;
	}

	// Randomizes everything except locked rows (state.locks).
	template <class RNG>
	inline void RandomizeUnlocked(const BodyConfig& a_config, BodyState& a_state, RNG& a_rng)
	{
		const BodyState r = Randomize(a_config, a_rng);
		if (!a_state.locks.type) {
			a_state.type = r.type;
		}
		if (!a_state.locks.height) {
			a_state.height = r.height;
		}
		if (!a_state.locks.skin) {
			a_state.skin = r.skin;
		}
		if (!a_state.locks.marking) {
			a_state.marking = r.marking;
		}
		for (const auto& d : a_config.sliders) {
			const auto lk = a_state.locks.sliders.find(d.id);
			if (lk == a_state.locks.sliders.end() || !lk->second) {
				a_state.sliders[d.id] = r.sliders.at(d.id);
			}
		}
	}

	// Preset format: one "key=value" per line.
	inline std::string Serialize(const BodyState& a_state)
	{
		std::ostringstream os;
		os << std::setprecision(9);
		os << "type=" << a_state.type.muscular << ',' << a_state.type.large << ',' << a_state.type.thin << '\n';
		os << "height=" << a_state.height << '\n';
		os << "skin=" << a_state.skin << '\n';
		os << "marking=" << a_state.marking << '\n';
		for (const auto& [id, value] : a_state.sliders) {
			os << "slider." << id << '=' << value << '\n';
		}
		return os.str();
	}

	// Unknown keys are ignored, bad numbers keep defaults, values are clamped.
	inline BodyState Deserialize(const BodyConfig& a_config, const std::string& a_text)
	{
		BodyState s = BodyState::Default(a_config);
		std::istringstream is(a_text);
		std::string line;

		auto parse = [](const std::string& str, float& out) {
			try {
				out = std::stof(str);
				return true;
			} catch (...) {
				return false;
			}
		};

		while (std::getline(is, line)) {
			const auto eq = line.find('=');
			if (eq == std::string::npos) {
				continue;
			}
			const std::string key = line.substr(0, eq);
			const std::string val = line.substr(eq + 1);

			if (key == "type") {
				std::array<float, 3> w{};
				std::istringstream vs(val);
				std::string part;
				std::size_t i = 0;
				bool ok = true;
				while (i < 3 && std::getline(vs, part, ',')) {
					ok = parse(part, w[i]) && ok;
					++i;
				}
				const float sum = std::max(w[0], 0.0f) + std::max(w[1], 0.0f) + std::max(w[2], 0.0f);
				if (ok && i == 3 && sum > 0.0f) {
					s.type = { std::max(w[0], 0.0f) / sum, std::max(w[1], 0.0f) / sum, std::max(w[2], 0.0f) / sum };
				}
			} else if (key == "height") {
				float f{};
				if (parse(val, f)) {
					s.height = Clamp01(f);
				}
			} else if (key == "skin") {
				float f{};
				if (parse(val, f)) {
					s.skin = std::clamp(static_cast<int>(f), 0, kSkinColorCount - 1);
				}
			} else if (key == "marking") {
				float f{};
				if (parse(val, f)) {
					s.marking = Clamp01(f);
				}
			} else if (key.rfind("slider.", 0) == 0) {
				const std::string id = key.substr(7);
				const auto it = s.sliders.find(id);
				float f{};
				if (it != s.sliders.end() && parse(val, f)) {
					it->second = Clamp01(f);
				}
			}
		}
		return s;
	}
}
