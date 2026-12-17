#include "version.h"
#include "LoadGame.h"
#include <chrono>

namespace
{
	bool InitLogger()
	{
#ifndef NDEBUG
		auto sink = std::make_shared<spdlog::sinks::msvc_sink_mt>();
#else
		auto path = logger::log_directory();
		if (!path) {
			return false;
		}

		*path /= "MaxSuPowerAttackControl.log";
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), false);
#endif

		auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));

#ifndef NDEBUG
		log->set_level(spdlog::level::trace);
	#else
	log->set_level(spdlog::level::info);
	log->flush_on(spdlog::level::err);
	#endif

		spdlog::set_default_logger(std::move(log));
		// Info-level lines are buffered by spdlog; make them visible while the game is
		// still running (and after a crash) instead of only on a clean shutdown.
		spdlog::flush_every(std::chrono::seconds(1));
		spdlog::set_pattern("%g(%#): [%^%l%$] %v"s);
		return true;
	}
}

SKSEPluginInfo(
	.Version = REL::Version{ 0, 3, 4, 0 },
	.Name = "MaxSuPowerAttackControl"sv,
	.Author = "MaxSu"sv,
	.SupportEmail = ""sv,
	.StructCompatibility = SKSE::StructCompatibility::Independent,
	.RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary,
	.MinimumSKSEVersion = 0
)

SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* a_skse)
{
	// The original plugin configured its logger and validated the runtime in
	// SKSEPlugin_Query. NG generates the query function, so those steps run at
	// the start of load; the accepted runtimes and resulting logger are identical.
	if (!InitLogger()) {
		return false;
	}

	logger::info("MaxSuPowerAttackControl v{}", MYFP_VERSION_VERSTRING);

	if (a_skse->IsEditor()) {
		logger::critical("Loaded in editor, marking as incompatible");
		return false;
	}

	const auto ver = a_skse->RuntimeVersion();
	if (ver < SKSE::RUNTIME_SSE_1_5_39) {
		logger::critical("Unsupported runtime version {}", ver.string());
		return false;
	}

	logger::info("MaxSuPowerAttackControl loaded");

	// Keep the original custom logger untouched (NG's Init would otherwise replace it).
	// Allocate the original 1 << 4 byte trampoline during Init instead of calling the
	// deprecated SKSE::AllocTrampoline wrapper afterwards.
	SKSE::InitInfo initInfo;
	initInfo.log = false;
	initInfo.trampoline = true;
	initInfo.trampolineSize = 1 << 4;
	SKSE::Init(a_skse, initInfo);

	auto g_message = SKSE::GetMessagingInterface();

	if (!g_message)
	{
		logger::error("Messaging Interface Not Found!");
		return false;
	}

	if (g_message->RegisterListener(MaxSuPowerAttackControl::EventCallback))
	{
		logger::info("Register Event Call Back!");
		return true;
	}

	return false;
}
