// SKSE plugin: recolours Custom Markers in memory once all plugins are loaded. CustomMarkers.dll on disk is not touched.
#include <windows.h>
#include <shlobj.h>

#include <cstdarg>
#include <cstdio>

#include "recolor.h"

#define PLUGIN_NAME "CustomMarkersUntarnished"
static constexpr std::uint32_t kPluginVersion = (0u << 24) | (4u << 16) | (3u << 4);  // 0.4.3

// Layouts from SKSE's PluginAPI.h.
struct PluginVersionData
{
	std::uint32_t dataVersion;
	std::uint32_t pluginVersion;
	char          name[256];
	char          author[256];
	char          supportEmail[252];
	std::uint32_t versionIndependenceEx;
	std::uint32_t versionIndependence;
	std::uint32_t compatibleVersions[16];
	std::uint32_t seVersionRequired;
};
static_assert(sizeof(PluginVersionData) == 848);

struct PluginInfo { std::uint32_t infoVersion; const char* name; std::uint32_t version; };
struct Message { const char* sender; std::uint32_t type; std::uint32_t dataLen; void* data; };
struct Messaging
{
	std::uint32_t interfaceVersion;
	bool (*RegisterListener)(std::uint32_t a_listener, const char* a_sender, void (*a_handler)(Message*));
};
struct SKSEInterface
{
	std::uint32_t skseVersion, runtimeVersion, editorVersion, isEditor;
	void* (*QueryInterface)(std::uint32_t a_id);
	std::uint32_t (*GetPluginHandle)();
};
static constexpr std::uint32_t kInterfaceMessaging = 5;
static constexpr std::uint32_t kMessagePostLoad = 0;

// Uses no game addresses and no game structures: Signatures + NoStructUse.
extern "C" __declspec(dllexport) constinit PluginVersionData SKSEPlugin_Version = {
	1, kPluginVersion, PLUGIN_NAME, "kxgcayh", "", 1u << 0, 1u << 1, {}, 0
};

static void Log(const char* a_format, ...)
{
	static wchar_t path[MAX_PATH * 2] = {};
	const bool first = !path[0];
	if (first) {
		PWSTR docs = nullptr;
		if (FAILED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs))) return;
		const bool gog = GetFileAttributesW(L"Galaxy64.dll") != INVALID_FILE_ATTRIBUTES;
		swprintf_s(path, L"%s\\My Games\\Skyrim Special Edition%s\\SKSE\\" PLUGIN_NAME ".log", docs, gog ? L" GOG" : L"");
		CoTaskMemFree(docs);
	}
	FILE* f = nullptr;
	if (_wfopen_s(&f, path, first ? L"w" : L"a") || !f) return;
	va_list args;
	va_start(args, a_format);
	vfprintf(f, a_format, args);
	va_end(args);
	fputc('\n', f);
	fclose(f);
}

static bool Write(std::uint8_t* a_dst, const void* a_src, std::size_t a_size)
{
	DWORD old;
	if (!VirtualProtect(a_dst, a_size, PAGE_EXECUTE_READWRITE, &old)) return false;
	std::memcpy(a_dst, a_src, a_size);
	VirtualProtect(a_dst, a_size, old, &old);
	FlushInstructionCache(GetCurrentProcess(), a_dst, a_size);
	return true;
}

static void OnMessage(Message* a_msg)
{
	if (!a_msg || a_msg->type != kMessagePostLoad) return;
	auto* image = reinterpret_cast<std::uint8_t*>(GetModuleHandleW(L"CustomMarkers.dll"));
	if (!image) {
		Log("CustomMarkers.dll is not loaded. Nothing to do.");
		return;
	}
	const auto r = recolor::Apply(image, Write);
	if (r.ok)
		Log("OK: %d colours changed in CustomMarkers.dll %s (memory only).", r.changed, r.version);
	else if (r.changed)
		Log("ERROR: stopped at '%s' after %d changes (memory protection).", r.failed, r.changed);
	else
		Log("SKIPPED: '%s' found %d times, expected %d. This Custom Markers version is not supported (known: 1.3.9, 1.4.0); nothing was changed.",
			r.failed, r.found, r.expected);
}

extern "C" __declspec(dllexport) bool SKSEPlugin_Query(const SKSEInterface* a_skse, PluginInfo* a_info)
{
	a_info->infoVersion = 1;
	a_info->name = PLUGIN_NAME;
	a_info->version = kPluginVersion;
	return !a_skse->isEditor;
}

extern "C" __declspec(dllexport) bool SKSEPlugin_Load(const SKSEInterface* a_skse)
{
	Log(PLUGIN_NAME " 0.4.3");
	auto* messaging = static_cast<Messaging*>(a_skse->QueryInterface(kInterfaceMessaging));
	if (!messaging || !messaging->RegisterListener(a_skse->GetPluginHandle(), "SKSE", OnMessage)) {
		Log("ERROR: could not register for SKSE messages.");
		return false;
	}
	return true;
}
