// Finds the fixed warm colours of CustomMarkers.dll in its loaded image and replaces them.
// No fixed offsets: every colour is found by value and instruction form, and the number of hits must match exactly.
// If any count differs (another version of the mod), nothing is changed.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace recolor
{
	using WriteFn = bool (*)(std::uint8_t* a_dst, const void* a_src, std::size_t a_size);

	struct Code { const char* name; std::uint8_t from[4], to[4]; int count; };  // RGBA, immediate of a mov
	struct Data { const char* name; float from[4], to[4]; };                    // one 16-byte constant

	inline constexpr Code kCode[] = {
		{ "panel background", { 18, 16, 12, 245 }, { 0, 0, 0, 173 }, 1 },
		{ "scrollbar and separators", { 140, 115, 65, 180 }, { 145, 138, 129, 173 }, 2 },
		{ "icon disc", { 20, 17, 13, 235 }, { 0, 0, 0, 235 }, 1 },
		{ "plate", { 30, 25, 18, 245 }, { 20, 20, 20, 245 }, 1 },
		{ "body text", { 230, 220, 200, 255 }, { 255, 255, 255, 255 }, 1 },
		{ "muted text", { 160, 150, 130, 255 }, { 170, 170, 170, 255 }, 15 },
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

	// mov r9d, imm32 | mov ebx, imm32 | mov dword ptr [rsp + disp8], imm32
	inline bool IsMovImmediate(const std::uint8_t* a_imm)
	{
		return (a_imm[-2] == 0x41 && a_imm[-1] == 0xB9) || a_imm[-1] == 0xBB ||
		       (a_imm[-4] == 0xC7 && a_imm[-3] == 0x44 && a_imm[-2] == 0x24);
	}

	inline constexpr int kMaxHits = 32;

	inline int FindCode(Range a_text, const std::uint8_t (&a_value)[4], std::uint8_t* (&a_hits)[kMaxHits])
	{
		int n = 0;
		for (std::size_t i = 4; i + 4 <= a_text.size; ++i) {
			auto* p = a_text.begin + i;
			if (std::memcmp(p, a_value, 4) == 0 && IsMovImmediate(p)) {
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

	struct Result { bool ok; int changed; const char* failed; int found, expected; };

	inline Result Apply(std::uint8_t* a_image, WriteFn a_write)
	{
		constexpr int codeN = sizeof(kCode) / sizeof(kCode[0]);
		constexpr int dataN = sizeof(kData) / sizeof(kData[0]);
		static std::uint8_t* code[codeN][kMaxHits];
		std::uint8_t* data[dataN] = {};
		std::uint8_t* cursor = nullptr;

		const Range text = Section(a_image, ".text");
		const Range rdata = Section(a_image, ".rdata");
		if (!text.begin || !rdata.begin) return { false, 0, "sections", 0, 2 };

		// Find everything first. Write only when all of it was found.
		for (int i = 0; i < codeN; ++i)
			if (const int n = FindCode(text, kCode[i].from, code[i]); n != kCode[i].count)
				return { false, 0, kCode[i].name, n, kCode[i].count };
		for (int i = 0; i < dataN; ++i)
			if (const int n = FindData(rdata, kData[i].from, 16, 16, data[i]); n != 1)
				return { false, 0, kData[i].name, n, 1 };
		if (const int n = FindData(rdata, kCursorFrom, 8, 4, cursor); n != 1)
			return { false, 0, "cursor", n, 1 };

		int changed = 0;
		for (int i = 0; i < codeN; ++i)
			for (int j = 0; j < kCode[i].count; ++j) {
				if (!a_write(code[i][j], kCode[i].to, 4)) return { false, changed, kCode[i].name, 0, 0 };
				++changed;
			}
		for (int i = 0; i < dataN; ++i) {
			if (!a_write(data[i], kData[i].to, 16)) return { false, changed, kData[i].name, 0, 0 };
			++changed;
		}
		if (!a_write(cursor, kCursorTo, 8)) return { false, changed, "cursor", 0, 0 };
		return { true, changed + 1, nullptr, 0, 0 };
	}
}
