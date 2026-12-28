// Runs the plugin's own Apply() on a DLL laid out as Windows maps it, and writes the result for build.py to inspect.
// usage: apply_test <dll> <out image> [break]   break: alter one colour first; Apply must then change nothing.
#include "../src/recolor.h"
#include <cstdio>
#include <vector>
static bool Write(std::uint8_t* d, const void* s, std::size_t n) { std::memcpy(d, s, n); return true; }
int main(int argc, char** argv)
{
	std::vector<std::uint8_t> b;
	FILE* f = std::fopen(argv[1], "rb");
	for (int c; (c = std::fgetc(f)) != EOF;) b.push_back(static_cast<std::uint8_t>(c));
	std::fclose(f);
	auto u32 = [&](std::size_t o) { std::uint32_t v; std::memcpy(&v, &b[o], 4); return v; };
	auto u16 = [&](std::size_t o) { std::uint16_t v; std::memcpy(&v, &b[o], 2); return v; };
	const auto pe = u32(0x3C);
	std::vector<std::uint8_t> m(u32(pe + 24 + 56));
	std::memcpy(m.data(), b.data(), u32(pe + 24 + 60));
	for (int i = 0; i < u16(pe + 6); ++i) {
		const auto s = pe + 24 + u16(pe + 20) + 40 * i;
		const auto vs = u32(s + 8), rs = u32(s + 16);
		std::memcpy(&m[u32(s + 12)], &b[u32(s + 20)], vs < rs ? vs : rs);
	}
	if (argc > 3) { std::uint8_t* h; auto r = recolor::Section(m.data(), ".rdata"); recolor::FindData(r, recolor::kCursorFrom, 8, 4, h); h[0] ^= 1; }
	const auto before = m;
	const auto r = recolor::Apply(m.data(), Write);
	std::printf("ok=%d changed=%d failed=%s untouched=%d version=%s\n", r.ok, r.changed, r.failed ? r.failed : "-", m == before,
	            r.version ? r.version : "-");
	f = std::fopen(argv[2], "wb"); std::fwrite(before.data(), 1, m.size(), f); std::fwrite(m.data(), 1, m.size(), f); std::fclose(f);
	return 0;
}
