#pragma once
// Maps BodyState to skeleton node scales for the vanilla body (no morph targets).
// Only uniform scales are used: NiTransform has a single scale value, and the
// animation system does not overwrite it, so it survives between frames.
// No game dependencies, unit-testable.
//
// The triangle effect is relative to its center, so the default state is neutral.
// Spine scales propagate to everything above them, so the neck gets the inverse
// to keep the head size unchanged.

#include "BodyModel.h"

#include <string>
#include <vector>

namespace Athones
{
	struct BoneScale
	{
		std::string node;
		float scale{ 1.0f };
	};

	namespace bones
	{
		inline constexpr const char* kRoot = "NPC Root [Root]";
		inline constexpr const char* kSpine0 = "NPC Spine [Spn0]";
		inline constexpr const char* kSpine1 = "NPC Spine1 [Spn1]";
		inline constexpr const char* kSpine2 = "NPC Spine2 [Spn2]";
		inline constexpr const char* kNeck = "NPC Neck [Neck]";
		inline constexpr const char* kLUpperArm = "NPC L UpperArm [LUar]";
		inline constexpr const char* kRUpperArm = "NPC R UpperArm [RUar]";
		inline constexpr const char* kLThigh = "NPC L Thigh [LThg]";
		inline constexpr const char* kRThigh = "NPC R Thigh [RThg]";
	}

	inline float SignedSlider(const BodyState& a_state, const char* a_id)
	{
		const auto it = a_state.sliders.find(a_id);
		if (it == a_state.sliders.end()) {
			return 0.0f;
		}
		return (Clamp01(it->second) - 0.5f) * 2.0f;
	}

	inline float TypeEffect(const BodyWeights& a_w, float a_muscular, float a_large, float a_thin)
	{
		constexpr float c = 1.0f / 3.0f;
		return (a_w.muscular - c) * a_muscular + (a_w.large - c) * a_large + (a_w.thin - c) * a_thin;
	}

	inline std::vector<BoneScale> ComputeBoneScales(const BodyConfig& a_config, const BodyState& a_state)
	{
		const auto& w = a_state.type;
		const float torso = SignedSlider(a_state, "torso");
		const float chest = SignedSlider(a_state, "chest");
		const float gut = SignedSlider(a_state, "gut");
		const float waist = SignedSlider(a_state, "waist");

		auto lim = [](float v) { return std::clamp(v, 0.7f, 1.4f); };

		const float s0 = lim(1.0f + TypeEffect(w, 0.03f, 0.09f, -0.06f) + 0.10f * waist);
		const float s1 = lim(1.0f + TypeEffect(w, 0.06f, 0.08f, -0.06f) + 0.08f * torso + 0.10f * gut);
		const float s2 = lim(1.0f + TypeEffect(w, 0.09f, 0.06f, -0.06f) + 0.08f * torso + 0.10f * chest);
		const float arm = lim(1.0f + TypeEffect(w, 0.18f, 0.08f, -0.09f));
		const float thigh = lim(1.0f + TypeEffect(w, 0.09f, 0.18f, -0.09f));

		return {
			{ bones::kRoot, HeightToScale(a_config, a_state.height) },
			{ bones::kSpine0, s0 },
			{ bones::kSpine1, s1 },
			{ bones::kSpine2, s2 },
			{ bones::kNeck, 1.0f / (s0 * s1 * s2) },
			{ bones::kLUpperArm, arm },
			{ bones::kRUpperArm, arm },
			{ bones::kLThigh, thigh },
			{ bones::kRThigh, thigh },
		};
	}
}
