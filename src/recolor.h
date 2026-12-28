// Finds the fixed warm colours of CustomMarkers.dll in its loaded image and replaces them.
// No fixed offsets: every colour is found by value and instruction form, and the number of hits must match exactly.
// The counts must match one known Custom Markers version exactly (kVersions); otherwise nothing is changed.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace recolor
{
	using WriteFn = bool (*)(std::uint8_t* a_dst, const void* a_src, std::size_t a_size);

	inline constexpr const char* kVersions[] = { "1.3.9", "1.4.0" };
	inline constexpr int kVersionN = sizeof(kVersions) / sizeof(kVersions[0]);

	struct Code { const char* name; std::uint8_t from[4], to[4]; int count[kVersionN]; };  // RGBA, immediate of a mov or an or; hits per version
	struct Data { const char* name; float from[4], to[4]; };                    // one 16-byte constant

	inline constexpr Code kCode[] = {
		{ "panel background", { 18, 16, 12, 245 }, { 0, 0, 0, 173 }, { 1, 1 } },
		{ "scrollbar and separators", { 140, 115, 65, 180 }, { 145, 138, 129, 173 }, { 2, 1 } },
		{ "icon disc", { 20, 17, 13, 235 }, { 0, 0, 0, 235 }, { 1, 2 } },
		{ "plate", { 30, 25, 18, 245 }, { 20, 20, 20, 245 }, { 1, 5 } },
		{ "body text", { 230, 220, 200, 255 }, { 255, 255, 255, 255 }, { 1, 4 } },
		{ "muted text", { 160, 150, 130, 255 }, { 170, 170, 170, 255 }, { 15, 21 } },
		// Alpha 0: the code ORs in an alpha that changes at run time.
		{ "titles and highlights", { 255, 220, 140, 255 }, { 255, 255, 255, 255 }, { 0, 9 } },
		{ "fading titles", { 255, 220, 140, 0 }, { 255, 255, 255, 0 }, { 3, 4 } },
		{ "hover text", { 255, 245, 210, 255 }, { 255, 255, 255, 255 }, { 0, 3 } },
		{ "fading hover text", { 255, 245, 210, 0 }, { 255, 255, 255, 0 }, { 1, 2 } },
		{ "fading body text", { 230, 220, 200, 0 }, { 255, 255, 255, 0 }, { 1, 1 } },
		{ "fading muted text", { 160, 150, 130, 0 }, { 170, 170, 170, 0 }, { 2, 3 } },
		{ "fading border", { 140, 115, 65, 0 }, { 145, 138, 129, 0 }, { 1, 1 } },
		{ "fading panel background", { 18, 16, 12, 0 }, { 0, 0, 0, 0 }, { 2, 2 } },
		{ "fading icon disc", { 20, 17, 13, 0 }, { 0, 0, 0, 0 }, { 0, 1 } },
		{ "key cap", { 16, 14, 11, 235 }, { 0, 0, 0, 235 }, { 2, 1 } },
		{ "hold names", { 240, 228, 200, 0 }, { 255, 255, 255, 0 }, { 0, 1 } },
		{ "hold borders", { 230, 225, 205, 72 }, { 220, 220, 220, 72 }, { 0, 1 } },
		{ "card picture tint", { 235, 223, 202, 0 }, { 225, 225, 225, 0 }, { 0, 1 } },
		{ "beacon label", { 245, 235, 210, 0 }, { 255, 255, 255, 0 }, { 1, 1 } },
		{ "marker hover", { 255, 220, 80, 255 }, { 255, 255, 255, 255 }, { 2, 3 } },
		{ "pin hover", { 255, 230, 110, 255 }, { 255, 255, 255, 255 }, { 3, 4 } },
		{ "hover glow", { 255, 225, 120, 0 }, { 255, 255, 255, 0 }, { 4, 4 } },
		{ "hover glow core", { 255, 235, 150, 0 }, { 255, 255, 255, 0 }, { 2, 2 } },
		{ "player pulse", { 255, 220, 120, 0 }, { 255, 255, 255, 0 }, { 1, 1 } },
		{ "player pulse core", { 255, 240, 180, 0 }, { 255, 255, 255, 0 }, { 1, 1 } },
	};

	// Shading that turns any colour gold: red, green and blue are scaled by different constants. The instructions are
	// pointed at one shared constant, so the shading stays and the hue does not change. Constants in code order.
	struct Shade { const char* name; int n; float from[3]; float to; int count[kVersionN]; };

	inline constexpr Shade kShade[] = {
		{ "card light", 3, { .75f, .60f, .35f }, .35f, { 0, 1 } },   // CardSurface::DrawLamplight
		{ "card icons", 3, { .52f, .66f, .78f }, .66f, { 0, 2 } },   // MapDraw::ShadeIconGilded
		{ "card border", 2, { 1.6f, 1.25f }, 1.f, { 0, 1 } },        // CardSurface::GildedColour, exponents
	};

	inline constexpr Data kData[] = {
		{ "pop-up hover", { .55f, .45f, .25f, .40f }, { 1.f, 1.f, 1.f, .15f } },
		{ "pop-up background", { .07f, .06f, .05f, .97f }, { 0.f, 0.f, 0.f, .90f } },
		{ "window background", { .07f, .06f, .05f, 1.f }, { .04f, .04f, .04f, 1.f } },
		{ "field background", { .14f, .12f, .09f, 1.f }, { .12f, .12f, .12f, 1.f } },
		{ "button", { .27f, .22f, .14f, 1.f }, { .20f, .20f, .20f, 1.f } },
		{ "borders and button hover", { .55f, .45f, .25f, 1.f }, { .42f, .40f, .38f, 1.f } },
		{ "check mark and pressed button", { .70f, .58f, .32f, 1.f }, { .75f, .75f, .75f, 1.f } },
		{ "hint text", { .63f, .59f, .51f, 1.f }, { .67f, .67f, .67f, 1.f } },
		{ "titles", { 1.f, .86f, .55f, 1.f }, { 1.f, 1.f, 1.f, 1.f } },
		{ "window text", { .90f, .86f, .78f, 1.f }, { 1.f, 1.f, 1.f, 1.f } },
		{ "scrollbar track", { .10f, .08f, .06f, .6f }, { 0.f, 0.f, 0.f, .6f } },
		{ "section header", { .20f, .16f, .10f, 1.f }, { .16f, .16f, .16f, 1.f } },
		{ "section header hover", { .34f, .27f, .15f, 1.f }, { .27f, .27f, .27f, 1.f } },
		{ "scrollbar handle", { .40f, .33f, .19f, 1.f }, { .31f, .31f, .31f, 1.f } },
		{ "section header pressed", { .44f, .35f, .19f, 1.f }, { .35f, .35f, .35f, 1.f } },
		{ "slider handle", { .62f, .50f, .28f, 1.f }, { .60f, .60f, .60f, 1.f } },
		{ "slider handle pressed", { .85f, .70f, .38f, 1.f }, { .85f, .85f, .85f, 1.f } },
		{ "menu section title", { .88f, .84f, .72f, 1.f }, { 1.f, 1.f, 1.f, 1.f } },
		{ "menu list title", { .96f, .84f, .56f, 1.f }, { 1.f, 1.f, 1.f, 1.f } },
	};

	// DrawCursor tints the cursor to (255, 255 - 41a, 255 - 115a) on hover. Zero keeps it white.
	inline constexpr float kCursorFrom[2] = { 41.f, 115.f };
	inline constexpr float kCursorTo[2] = { 0.f, 0.f };

	struct Range { std::uint8_t* begin; std::size_t size; };

	inline Range Section(std::uint8_t* a_image, const char* a_name)
	{
		std::uint32_t pe, va, size;
		std::uint16_t count, optional;
		std::memcpy(&pe, a_image + 0x3C, 4);
		std::memcpy(&count, a_image + pe + 6, 2);
		std::memcpy(&optional, a_image + pe + 20, 2);
		for (std::uint16_t i = 0; i < count; ++i) {
			const auto* s = a_image + pe + 24 + optional + 40 * i;
			char name[9] = {};
			std::memcpy(name, s, 8);
			if (std::strcmp(name, a_name) == 0) {
				std::memcpy(&size, s + 8, 4);
				std::memcpy(&va, s + 12, 4);
				return { a_image + va, size };
			}
		}
		return { nullptr, 0 };
	}

	// mov r32, imm32 | mov dword ptr [rsp + disp8], imm32 | mov dword ptr [rbp + disp8], imm32 | or eax, imm32 | or r32, imm32
	inline bool IsColourImmediate(const std::uint8_t* a_imm)
	{
		return (a_imm[-1] >= 0xB8 && a_imm[-1] <= 0xBF) ||
		       (a_imm[-4] == 0xC7 && a_imm[-3] == 0x44 && a_imm[-2] == 0x24) ||
		       (a_imm[-3] == 0xC7 && a_imm[-2] == 0x45) ||
		       a_imm[-1] == 0x0D || (a_imm[-2] == 0x81 && a_imm[-1] >= 0xC8 && a_imm[-1] <= 0xCF);
	}

	inline constexpr int kMaxHits = 32;

	inline int FindCode(Range a_text, const std::uint8_t (&a_value)[4], std::uint8_t* (&a_hits)[kMaxHits])
	{
		int n = 0;
		for (std::size_t i = 4; i + 4 <= a_text.size; ++i) {
			auto* p = a_text.begin + i;
			if (std::memcmp(p, a_value, 4) == 0 && IsColourImmediate(p)) {
				if (n < kMaxHits) a_hits[n] = p;
				++n;
			}
		}
		return n;
	}

	inline int FindData(Range a_rdata, const void* a_value, std::size_t a_size, std::size_t a_align, std::uint8_t*& a_hit)
	{
		int n = 0;
		for (std::size_t i = 0; i + a_size <= a_rdata.size; i += a_align) {
			if (std::memcmp(a_rdata.begin + i, a_value, a_size) == 0) {
				a_hit = a_rdata.begin + i;
				++n;
			}
		}
		return n;
	}

	// movss or mulss xmm, dword ptr [rip + disp32]. Returns the disp32 if the constant it reads is a_value, else null.
	inline std::uint8_t* ConstantLoad(Range a_text, Range a_rdata, std::size_t a_at, float a_value)
	{
		auto* p = a_text.begin + a_at;
		if (a_at + 9 > a_text.size || p[0] != 0xF3) return nullptr;
		if ((p[1] & 0xF0) == 0x40) ++p;
		if (p[1] != 0x0F || (p[2] != 0x10 && p[2] != 0x59) || (p[3] & 0xC7) != 0x05) return nullptr;
		std::int32_t disp;
		std::memcpy(&disp, p + 4, 4);
		const std::ptrdiff_t at = (p + 8 - a_rdata.begin) + disp;
		if (at < 0 || static_cast<std::size_t>(at) + 4 > a_rdata.size) return nullptr;
		return std::memcmp(a_rdata.begin + at, &a_value, 4) == 0 ? p + 4 : nullptr;
	}

	struct ShadeHit { std::uint8_t* disp[3]; };
	inline constexpr int kMaxShades = 4;
	inline constexpr std::size_t kShadeReach = 96;  // bytes between two constants of one colour

	inline int FindShade(Range a_text, Range a_rdata, const Shade& a_shade, ShadeHit (&a_hits)[kMaxShades])
	{
		int n = 0;
		for (std::size_t i = 0; i < a_text.size; ++i) {
			ShadeHit hit{};
			hit.disp[0] = ConstantLoad(a_text, a_rdata, i, a_shade.from[0]);
			if (!hit.disp[0]) continue;
			std::size_t at = i;
			int k = 1;
			for (; k < a_shade.n; ++k) {
				const std::size_t end = at + kShadeReach;
				while (++at < end && !(hit.disp[k] = ConstantLoad(a_text, a_rdata, at, a_shade.from[k]))) {}
				if (!hit.disp[k]) break;
			}
			if (k < a_shade.n) continue;
			if (n < kMaxShades) a_hits[n] = hit;
			++n;
		}
		return n;
	}

	inline const std::uint8_t* FindFloat(Range a_rdata, float a_value)
	{
		for (std::size_t i = 0; i + 4 <= a_rdata.size; i += 4)
			if (std::memcmp(a_rdata.begin + i, &a_value, 4) == 0) return a_rdata.begin + i;
		return nullptr;
	}

	struct Result { bool ok; int changed; const char* failed; int found, expected; const char* version; };

	inline Result Apply(std::uint8_t* a_image, WriteFn a_write)
	{
		constexpr int codeN = sizeof(kCode) / sizeof(kCode[0]);
		constexpr int dataN = sizeof(kData) / sizeof(kData[0]);
		static std::uint8_t* code[codeN][kMaxHits];
		std::uint8_t* data[dataN] = {};
		constexpr int shadeN = sizeof(kShade) / sizeof(kShade[0]);
		static ShadeHit shade[shadeN][kMaxShades];
		const std::uint8_t* shadeTo[shadeN] = {};
		std::uint8_t* cursor = nullptr;

		const Range text = Section(a_image, ".text");
		const Range rdata = Section(a_image, ".rdata");
		if (!text.begin || !rdata.begin) return { false, 0, "sections", 0, 2, nullptr };

		// Find everything first. Write only when all of it was found.
		int found[codeN];
		for (int i = 0; i < codeN; ++i)
			found[i] = FindCode(text, kCode[i].from, code[i]);
		int v = kVersionN - 1;
		for (; v >= 0; --v) {
			bool all = true;
			for (int i = 0; i < codeN; ++i) all = all && found[i] == kCode[i].count[v];
			if (all) break;
		}
		if (v < 0) {  // report the first mismatch against the newest version
			int i = 0;
			while (found[i] == kCode[i].count[kVersionN - 1]) ++i;
			return { false, 0, kCode[i].name, found[i], kCode[i].count[kVersionN - 1], nullptr };
		}
		for (int i = 0; i < dataN; ++i)
			if (const int n = FindData(rdata, kData[i].from, 16, 16, data[i]); n != 1)
				return { false, 0, kData[i].name, n, 1, nullptr };
		for (int i = 0; i < shadeN; ++i) {
			if (const int n = FindShade(text, rdata, kShade[i], shade[i]); n != kShade[i].count[v])
				return { false, 0, kShade[i].name, n, kShade[i].count[v], nullptr };
			shadeTo[i] = FindFloat(rdata, kShade[i].to);
			if (kShade[i].count[v] && !shadeTo[i]) return { false, 0, kShade[i].name, 0, 1, nullptr };
		}
		if (const int n = FindData(rdata, kCursorFrom, 8, 4, cursor); n != 1)
			return { false, 0, "cursor", n, 1, nullptr };

		int changed = 0;
		for (int i = 0; i < codeN; ++i)
			for (int j = 0; j < kCode[i].count[v]; ++j) {
				if (!a_write(code[i][j], kCode[i].to, 4)) return { false, changed, kCode[i].name, 0, 0, kVersions[v] };
				++changed;
			}
		for (int i = 0; i < dataN; ++i) {
			if (!a_write(data[i], kData[i].to, 16)) return { false, changed, kData[i].name, 0, 0, kVersions[v] };
			++changed;
		}
		for (int i = 0; i < shadeN; ++i)
			for (int j = 0; j < kShade[i].count[v]; ++j) {
				for (int k = 0; k < kShade[i].n; ++k) {
					auto* disp = shade[i][j].disp[k];
					const auto to = static_cast<std::int32_t>(shadeTo[i] - (disp + 4));
					if (!a_write(disp, &to, 4)) return { false, changed, kShade[i].name, 0, 0, kVersions[v] };
				}
				++changed;
			}
		if (!a_write(cursor, kCursorTo, 8)) return { false, changed, "cursor", 0, 0, kVersions[v] };
		return { true, changed + 1, nullptr, 0, 0, kVersions[v] };
	}
}
