// Headless smoke test: runs the panel through real ImGui frames with no renderer.
#include "../src/BodyPanel.h"
#include <cassert>
#include <cstdio>

using namespace Athones;

int main()
{
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.DisplaySize = ImVec2(1920, 1080);
	unsigned char* px;
	int tw, th;
	io.Fonts->GetTexDataAsRGBA32(&px, &tw, &th);

	const auto cfg = BodyConfig::Default();
	auto st = BodyState::Default(cfg);
	GearMode gear = GearMode::None;
	std::mt19937 rng(1);
	PanelResult res;

	auto frame = [&]() {
		io.DeltaTime = 1.0f / 60.0f;
		ImGui::NewFrame();
		res = DrawBodyPanel(cfg, st, gear, rng);
		ImGui::Render();
	};

	frame();
	frame();
	assert(ImGui::GetDrawData()->TotalVtxCount > 100);
	assert(res.triangleMax.x > res.triangleMin.x);

	// Drag to the Muscular apex (top center of the triangle rect).
	const float cx = (res.triangleMin.x + res.triangleMax.x) * 0.5f;
	io.AddMousePosEvent(cx, res.triangleMin.y + 2.0f);
	frame();
	io.AddMouseButtonEvent(0, true);
	frame();
	io.AddMousePosEvent(cx, res.triangleMin.y + 1.0f);
	frame();
	io.AddMouseButtonEvent(0, false);
	frame();
	assert(st.type.muscular > 0.95f);
	std::printf("muscular weight after drag: %.3f\n", st.type.muscular);

	// Drag to bottom-left corner: Large.
	io.AddMousePosEvent(res.triangleMin.x + 1.0f, res.triangleMax.y - 1.0f);
	frame();
	io.AddMouseButtonEvent(0, true);
	frame();
	io.AddMousePosEvent(res.triangleMin.x, res.triangleMax.y);
	frame();
	io.AddMouseButtonEvent(0, false);
	frame();
	assert(st.type.large > 0.95f);
	std::printf("large weight after drag: %.3f\n", st.type.large);

	// Other resolutions must not assert or crash.
	for (ImVec2 d : { ImVec2(1280, 720), ImVec2(2560, 1440), ImVec2(3840, 2160) }) {
		io.DisplaySize = d;
		frame();
		frame();
		assert(ImGui::GetDrawData()->TotalVtxCount > 100);
	}

	ImGui::DestroyContext();
	std::puts("all panel tests passed");
	return 0;
}
