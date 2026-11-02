#pragma once
// ImGui body customization panel. Layout recreated from the ESO character
// creation screen (right-side panel, triangle picker, thin-line sliders with
// padlocks). All drawing is done with ImGui primitives: no ESO assets.
//
// Backend independent: this only issues ImGui calls. The D3D11/Win32 hook that
// calls DrawBodyPanel once per frame lives elsewhere.

#include "BodyModel.h"

#include <imgui.h>
#include <random>

namespace Athones
{
	enum class GearMode
	{
		None,
		Current
	};

	struct PanelResult
	{
		bool changed{ false };     // any value edited this frame
		bool randomized{ false };  // Randomize Appearance clicked
		bool back{ false };
		bool create{ false };
		ImVec2 triangleMin{};      // triangle hit rect, screen space (also used by tests)
		ImVec2 triangleMax{};
	};

	PanelResult DrawBodyPanel(const BodyConfig& a_config, BodyState& a_state, GearMode& a_gear, std::mt19937& a_rng);
}
