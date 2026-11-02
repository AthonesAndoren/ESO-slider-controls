#include "UiHook.h"

namespace
{
	constexpr std::uint32_t kUniqueId = 'ATBM';
	constexpr std::uint32_t kBodyRecord = 'BODY';

	void SetupLog()
	{
		auto path = logger::log_directory();
		if (!path) {
			return;
		}
		*path /= "AthonesBodyMenu.log"sv;
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
		auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);
		spdlog::set_default_logger(std::move(log));
	}

	class MenuSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		static MenuSink* GetSingleton()
		{
			static MenuSink singleton;
			return &singleton;
		}

		RE::BSEventNotifyControl ProcessEvent(
			const RE::MenuOpenCloseEvent* a_event,
			RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
		{
			if (a_event && a_event->menuName == RE::RaceSexMenu::MENU_NAME) {
				logger::info("RaceSex Menu {}", a_event->opening ? "opened" : "closed");
				Athones::Ui::SetMenuOpen(a_event->opening);
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	void OnSave(SKSE::SerializationInterface* a_intfc)
	{
		const std::string text = Athones::Ui::SaveState();
		if (text.empty()) {
			return;
		}
		if (a_intfc->OpenRecord(kBodyRecord, 1)) {
			const auto len = static_cast<std::uint32_t>(text.size());
			a_intfc->WriteRecordData(len);
			a_intfc->WriteRecordData(text.data(), len);
		}
	}

	void OnLoad(SKSE::SerializationInterface* a_intfc)
	{
		std::string text;
		std::uint32_t type, version, length;
		while (a_intfc->GetNextRecordInfo(type, version, length)) {
			if (type == kBodyRecord) {
				std::uint32_t len = 0;
				a_intfc->ReadRecordData(len);
				text.assign(len, '\0');
				a_intfc->ReadRecordData(text.data(), len);
			}
		}
		Athones::Ui::LoadState(text);
	}

	void OnRevert(SKSE::SerializationInterface*)
	{
		Athones::Ui::ResetState();
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
			if (auto ui = RE::UI::GetSingleton()) {
				ui->AddEventSink<RE::MenuOpenCloseEvent>(MenuSink::GetSingleton());
				logger::info("Menu sink registered");
			}
			Athones::Ui::Install();
		}
	}
}

// Version independent: one DLL, runs on SE 1.5.97 through AE 1.6.x via Address Library.
SKSEPluginInfo(
	.Version = { 0, 1, 0, 0 },
	.Name = "AthonesBodyMenu"sv,
	.Author = "Athones"sv,
	.StructCompatibility = SKSE::StructCompatibility::Independent,
	.RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary)

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SetupLog();
	logger::info("AthonesBodyMenu loaded");

	const auto ser = SKSE::GetSerializationInterface();
	ser->SetUniqueID(kUniqueId);
	ser->SetSaveCallback(OnSave);
	ser->SetLoadCallback(OnLoad);
	ser->SetRevertCallback(OnRevert);

	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
