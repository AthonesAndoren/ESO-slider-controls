#pragma once
// Writes BodyState to the player skeleton. Game thread only.

#include "BodyModel.h"

namespace Athones
{
	// Sets node scales on the player's 3D. Returns false if the player has no 3D yet.
	bool ApplyToPlayer(const BodyConfig& a_config, const BodyState& a_state);

	// Re-applies when the engine rebuilt the skeleton (cell change, load, race change).
	void ReapplyIfNeeded(const BodyConfig& a_config, const BodyState& a_state);

	// Hides/shows the vanilla RaceSex Menu while our panel is open.
	void SetVanillaMenuVisible(bool a_visible);
}
