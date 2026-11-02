#include "UiHook.h"

#include "BodyApply.h"
#include "BodyPanel.h"

#include <imgui_impl_dx11.h>

#include <mutex>
#include <random>

namespace Athones::Ui
{
	namespace
	{
		using PresentFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);

		std::mutex g_mutex;
		BodyConfig g_config = BodyConfig::Default();
		BodyState g_state = BodyState::Default(g_config);
		GearMode g_gear = GearMode::None;
		std::mt19937 g_rng{ std::random_device{}() };

		bool g_enabled = false;  // body edits exist, keep applying them
		bool g_visible = false;
		bool g_menuOpen = false;
		bool g_imguiReady = false;
		HWND g_hwnd = nullptr;

		PresentFn g_originalPresent = nullptr;

		void QueueApply()
		{
			BodyConfig cfg;
			BodyState st;
			{
				std::lock_guard lock(g_mutex);
				cfg = g_config;
				st = g_state;
			}
			SKSE::GetTaskInterface()->AddTask([cfg, st]() { ApplyToPlayer(cfg, st); });
		}

		void QueueReapplyCheck()
		{
			BodyConfig cfg;
			BodyState st;
			{
				std::lock_guard lock(g_mutex);
				if (!g_enabled) {
					return;
				}
				cfg = g_config;
				st = g_state;
			}
			SKSE::GetTaskInterface()->AddTask([cfg, st]() { ReapplyIfNeeded(cfg, st); });
		}

		void SetVisible(bool a_visible)
		{
			{
				std::lock_guard lock(g_mutex);
				if (g_visible == a_visible) {
					return;
				}
				g_visible = a_visible;
			}
			SKSE::GetTaskInterface()->AddTask([a_visible]() { SetVanillaMenuVisible(!a_visible); });
		}

		bool EnsureImGui(IDXGISwapChain* a_swapChain)
		{
			if (g_imguiReady) {
				return true;
			}

			DXGI_SWAP_CHAIN_DESC desc{};
			if (FAILED(a_swapChain->GetDesc(&desc))) {
				return false;
			}
			ID3D11Device* device = nullptr;
			if (FAILED(a_swapChain->GetDevice(IID_PPV_ARGS(&device))) || !device) {
				return false;
			}
			ID3D11DeviceContext* context = nullptr;
			device->GetImmediateContext(&context);

			ImGui::CreateContext();
			ImGuiIO& io = ImGui::GetIO();
			io.IniFilename = nullptr;
			io.LogFilename = nullptr;

			const bool ok = ImGui_ImplDX11_Init(device, context);
			device->Release();
			if (context) {
				context->Release();
			}
			if (!ok) {
				return false;
			}

			g_hwnd = desc.OutputWindow;
			g_imguiReady = true;
			logger::info("ImGui initialized");
			return true;
		}

		void FeedInput(IDXGISwapChain* a_swapChain)
		{
			ImGuiIO& io = ImGui::GetIO();

			DXGI_SWAP_CHAIN_DESC desc{};
			a_swapChain->GetDesc(&desc);
			const float bw = static_cast<float>(desc.BufferDesc.Width);
			const float bh = static_cast<float>(desc.BufferDesc.Height);
			io.DisplaySize = ImVec2(bw, bh);
			io.DeltaTime = 1.0f / 60.0f;

			POINT pt{};
			RECT rc{};
			if (GetCursorPos(&pt) && ScreenToClient(g_hwnd, &pt) && GetClientRect(g_hwnd, &rc)) {
				const float cw = static_cast<float>(rc.right - rc.left);
				const float ch = static_cast<float>(rc.bottom - rc.top);
				if (cw > 0 && ch > 0) {
					io.AddMousePosEvent(pt.x * bw / cw, pt.y * bh / ch);
				}
			}
			const bool focused = GetForegroundWindow() == g_hwnd;
			io.AddMouseButtonEvent(0, focused && (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0);
		}

		void RenderFrame(IDXGISwapChain* a_swapChain)
		{
			if (!EnsureImGui(a_swapChain)) {
				return;
			}

			FeedInput(a_swapChain);
			ImGui_ImplDX11_NewFrame();
			ImGui::NewFrame();

			PanelResult res;
			{
				std::lock_guard lock(g_mutex);
				res = DrawBodyPanel(g_config, g_state, g_gear, g_rng);
				if (res.changed) {
					g_enabled = true;
				}
			}
			ImGui::Render();

			ID3D11Device* device = nullptr;
			ID3D11DeviceContext* context = nullptr;
			ID3D11Texture2D* backBuffer = nullptr;
			ID3D11RenderTargetView* rtv = nullptr;
			if (SUCCEEDED(a_swapChain->GetDevice(IID_PPV_ARGS(&device))) && device) {
				device->GetImmediateContext(&context);
				if (SUCCEEDED(a_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))) && backBuffer) {
					device->CreateRenderTargetView(backBuffer, nullptr, &rtv);
				}
			}
			if (context && rtv) {
				context->OMSetRenderTargets(1, &rtv, nullptr);
				ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
			}
			if (rtv) rtv->Release();
			if (backBuffer) backBuffer->Release();
			if (context) context->Release();
			if (device) device->Release();

			if (res.changed) {
				QueueApply();
			}
			if (res.back || res.create) {
				SetVisible(false);
			}
		}

		HRESULT STDMETHODCALLTYPE HookedPresent(IDXGISwapChain* a_swapChain, UINT a_sync, UINT a_flags)
		{
			static bool f8Was = false;
			static std::uint32_t frame = 0;

			const bool f8 = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
			if (f8 && !f8Was) {
				bool open;
				bool visible;
				{
					std::lock_guard lock(g_mutex);
					open = g_menuOpen;
					visible = g_visible;
				}
				if (open) {
					SetVisible(!visible);
				}
			}
			f8Was = f8;

			if ((++frame % 30) == 0) {
				QueueReapplyCheck();
			}

			bool visible;
			{
				std::lock_guard lock(g_mutex);
				visible = g_visible;
			}
			if (visible) {
				RenderFrame(a_swapChain);
			}

			return g_originalPresent(a_swapChain, a_sync, a_flags);
		}

		// Reads the IDXGISwapChain vtable from a throwaway swap chain. The vtable is
		// shared by every swap chain of that class, so patching it hooks the game's too.
		void** GetSwapChainVTable()
		{
			WNDCLASSEXA wc{};
			wc.cbSize = sizeof(wc);
			wc.lpfnWndProc = DefWindowProcA;
			wc.hInstance = GetModuleHandleA(nullptr);
			wc.lpszClassName = "AthonesDummyWindow";
			RegisterClassExA(&wc);
			HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

			DXGI_SWAP_CHAIN_DESC sd{};
			sd.BufferCount = 1;
			sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
			sd.OutputWindow = hwnd;
			sd.SampleDesc.Count = 1;
			sd.Windowed = TRUE;

			IDXGISwapChain* sc = nullptr;
			ID3D11Device* dev = nullptr;
			ID3D11DeviceContext* ctx = nullptr;
			HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
				D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx);
			if (FAILED(hr)) {
				hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0,
					D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx);
			}

			void** vtable = nullptr;
			if (SUCCEEDED(hr) && sc) {
				vtable = *reinterpret_cast<void***>(sc);
			}

			// The vtable lives in dxgi.dll, not in the objects, so it outlives them.
			if (sc) sc->Release();
			if (ctx) ctx->Release();
			if (dev) dev->Release();
			DestroyWindow(hwnd);
			UnregisterClassA(wc.lpszClassName, wc.hInstance);
			return vtable;
		}
	}

	void Install()
	{
		void** vtable = GetSwapChainVTable();
		if (!vtable) {
			logger::error("Could not read swap chain vtable, panel disabled");
			return;
		}

		constexpr std::size_t kPresentIndex = 8;
		DWORD oldProtect{};
		if (!VirtualProtect(&vtable[kPresentIndex], sizeof(void*), PAGE_READWRITE, &oldProtect)) {
			logger::error("VirtualProtect failed, panel disabled");
			return;
		}
		g_originalPresent = reinterpret_cast<PresentFn>(vtable[kPresentIndex]);
		vtable[kPresentIndex] = reinterpret_cast<void*>(&HookedPresent);
		VirtualProtect(&vtable[kPresentIndex], sizeof(void*), oldProtect, &oldProtect);
		logger::info("Present hook installed");
	}

	void SetMenuOpen(bool a_open)
	{
		{
			std::lock_guard lock(g_mutex);
			g_menuOpen = a_open;
		}
		if (!a_open) {
			SetVisible(false);
		}
	}

	std::string SaveState()
	{
		std::lock_guard lock(g_mutex);
		return g_enabled ? Serialize(g_state) : std::string{};
	}

	void LoadState(const std::string& a_text)
	{
		{
			std::lock_guard lock(g_mutex);
			if (a_text.empty()) {
				g_state = BodyState::Default(g_config);
				g_enabled = false;
			} else {
				g_state = Deserialize(g_config, a_text);
				g_enabled = true;
			}
		}
		if (!a_text.empty()) {
			QueueApply();
		}
	}

	void ResetState()
	{
		std::lock_guard lock(g_mutex);
		g_state = BodyState::Default(g_config);
		g_enabled = false;
	}
}
