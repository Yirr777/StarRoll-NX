// The European ROM's languages, played on the North American recompilation. Mario Party (Europe) (En,Fr,De) holds the
// same game with three message banks, English, German and French, each with the North American one's 1327 messages in
// the same order, and a file system that matches the North American one file for file but for a few pictures with
// words in them. So the European ROM need not be recompiled: with it beside the North American one, its German and
// French banks are added to the ROM the game reads, past its end (on_init, before the game starts), and the game's
// message module is pointed at the chosen one.
//
// The message module (func_8005B6D0, from the boot's func_8001A0F0) keeps the bank's ROM address at 0x800D8910, its
// count at 0x800D8914 and a copy of its table of offsets (from the bank's start) at the address in 0x800D8918; each
// message is read from the base plus its offset (func_8005B75C). Changing the language writes the base and the table,
// from the game's own thread (the input poll), whenever the base is not the chosen bank's: at boot, after the module
// read the North American one, and when the setting changes. A message on screen keeps its language until it is read
// again.
//
// General > Language: Auto (the console's language: German, French, otherwise English), English (the North American
// text), Deutsch, Français. Shown only with a European ROM in the program's folder. The pictures with words (title
// logos and such) stay in English.
//
// German and French need the European font's letters with accents and its widths: read here from the European ROM
// (its file system's dir 0, file 123, and its width table), written by nx_glyphs.cpp while German or French is chosen.
//
// Spanish, from a fan translation: PacoChan's "Mario Party en español" (v1.0, 2011) is the European ROM with its German
// bank in Spanish (its first message "Saludos.") and its font's letters with accents redrawn for Spanish. With that ROM
// in the program's folder too (the plain European one still gives German and French), General > Language has Español:
// its bank is added as the others are, and its font's letters and widths are written while it is chosen. Nothing of it
// is in the program: it is read from the ROM the person put there.

#include <switch.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <span>
#include <utility>
#include <string>
#include <variant>
#include <vector>

#include "recomp.h"
#include "librecomp/config.hpp"
#include "librecomp/game.hpp"

void nx_glyphs_european_font(std::span<const uint8_t> file, std::span<const uint8_t> widths); // nx_glyphs.cpp
void nx_glyphs_european_letters(int letters); // nx_glyphs.cpp: 0 North American, 1 European, 2 Spanish (fan)
void nx_glyphs_spanish_font(std::span<const uint8_t> file, std::span<const uint8_t> widths); // nx_glyphs.cpp

#ifndef MP_DIR
#define MP_DIR "sdmc:/switch/" NX_APP_ID
#endif

namespace {
    enum class Language : uint32_t { Auto, English, German, French, Spanish };

    const std::string language_option = "nx_language";
    std::vector<recomp::config::ConfigOptionEnumOption> language_options = {
        {(uint32_t)Language::Auto, "Auto", "Auto"},
        {(uint32_t)Language::English, "English", "English"},
        {(uint32_t)Language::German, "German", "Deutsch"},
        {(uint32_t)Language::French, "French", "Fran\xc3\xa7" "ais"},
    };
    const recomp::config::ConfigOptionEnumOption spanish_option = {(uint32_t)Language::Spanish, "Spanish", "Espa\xc3\xb1ol"};

    constexpr uint32_t MessageCount = 1327;
    constexpr uint32_t UsBank = 0xFCB860;
    // The European ROM's banks: English, German, French, and where the next data (its movie file system) starts.
    constexpr uint32_t EuGerman = 0x1007310, EuFrench = 0x101F110, EuBanksEnd = 0x10357D0;
    // Where the added banks go in the ROM the game reads: past the North American ROM's 32 MiB.
    constexpr uint32_t AddedAt = 0x02000000;
    // The European ROM's file system, its font for German and French (dir 0, file 123) and its width table for the
    // message letters (0x800CD564 in its RAM).
    constexpr uint32_t EuMainFs = 0x3373C0, EuFontDir = 0, EuFontFile = 123, EuWidths = 0xCE164, WidthsSize = 0x100;
    const gpr BankBase = (gpr)(int32_t)0x800D8910;
    const gpr BankCount = (gpr)(int32_t)0x800D8914;
    const gpr BankTable = (gpr)(int32_t)0x800D8918;

    std::filesystem::path eu_rom, es_rom; // the plain European ROM, the fan translation's
    std::atomic<uint32_t> chosen{(uint32_t)Language::Auto};
    uint32_t german_at = 0, french_at = 0, spanish_at = 0; // the added banks' ROM addresses, 0 if not added
    uint8_t *game_rdram = nullptr;
    u64 last_check = 0;

    uint32_t be32(const std::vector<uint8_t>& b, size_t at) {
        return (uint32_t)b[at] << 24 | (uint32_t)b[at + 1] << 16 | (uint32_t)b[at + 2] << 8 | b[at + 3];
    }

    uint32_t be32(std::span<const uint8_t> b, size_t at) {
        return (uint32_t)b[at] << 24 | (uint32_t)b[at + 1] << 16 | (uint32_t)b[at + 2] << 8 | b[at + 3];
    }

    // A ROM's bytes in .z64 order, whatever order the file has (.v64 swaps halfwords, .n64 words).
    void to_z64(std::vector<uint8_t>& b) {
        if (b.size() < 4)
            return;
        if (b[0] == 0x37) {
            for (size_t i = 0; i + 1 < b.size(); i += 2)
                std::swap(b[i], b[i + 1]);
        } else if (b[0] == 0x40) {
            for (size_t i = 0; i + 3 < b.size(); i += 4) {
                std::swap(b[i], b[i + 3]);
                std::swap(b[i + 1], b[i + 2]);
            }
        }
    }

    // Bytes [from, from + size) of a ROM file, in .z64 order (from and size multiples of 4).
    std::vector<uint8_t> read_rom_range(const std::filesystem::path& path, uint32_t from, uint32_t size) {
        std::vector<uint8_t> out;
        FILE *f = fopen(path.string().c_str(), "rb");
        if (f == nullptr)
            return out;
        uint8_t first = 0;
        if (fread(&first, 1, 1, f) == 1 && fseek(f, from, SEEK_SET) == 0) {
            out.resize(size);
            out.resize(fread(out.data(), 1, size, f));
            if (first == 0x37) {
                for (size_t i = 0; i + 1 < out.size(); i += 2)
                    std::swap(out[i], out[i + 1]);
            } else if (first == 0x40) {
                for (size_t i = 0; i + 3 < out.size(); i += 4) {
                    std::swap(out[i], out[i + 3]);
                    std::swap(out[i + 1], out[i + 2]);
                }
            }
        }
        fclose(f);
        return out;
    }

    std::vector<uint8_t> read_file(const std::filesystem::path& path, size_t limit) {
        std::vector<uint8_t> out;
        FILE *f = fopen(path.string().c_str(), "rb");
        if (f == nullptr)
            return out;
        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (size > 0) {
            out.resize(limit != 0 && (size_t)size > limit ? limit : (size_t)size);
            out.resize(fread(out.data(), 1, out.size(), f));
        }
        fclose(f);
        return out;
    }

    // Whether a European ROM is the fan translation's: its German bank's first message is "Saludos".
    bool is_spanish(const std::filesystem::path& path) {
        const std::vector<uint8_t> table = read_rom_range(path, 0x1007310, 8);
        if (table.size() < 8 || be32(table, 4) >= 0x10000)
            return false;
        const uint32_t at = 0x1007310 + be32(table, 4); // the first message: its size (2 bytes) and its text
        const std::vector<uint8_t> first = read_rom_range(path, at & ~3u, 16);
        const size_t skip = at & 3u;
        return first.size() >= skip + 9 && std::memcmp(first.data() + skip + 2, "Saludos", 7) == 0;
    }

    // The ROMs in the program's folder whose header is Mario Party's European one (NLBP): the plain one (eu_rom) and
    // the fan translation's (es_rom).
    void find_eu_roms() {
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(MP_DIR, ec)) {
            std::string ext = entry.path().extension().string();
            for (char& c : ext)
                c = (char)std::tolower((unsigned char)c);
            if (!entry.is_regular_file(ec) || (ext != ".z64" && ext != ".n64" && ext != ".v64"))
                continue;
            std::vector<uint8_t> h = read_file(entry.path(), 0x40);
            if (h.size() < 0x40)
                continue;
            to_z64(h);
            if (std::memcmp(h.data() + 0x20, "MarioParty", 10) != 0 || std::memcmp(h.data() + 0x3B, "NLBP", 4) != 0)
                continue;
            if (is_spanish(entry.path())) {
                if (es_rom.empty())
                    es_rom = entry.path();
            } else if (eu_rom.empty()) {
                eu_rom = entry.path();
            }
        }
    }

    uint32_t as_enum(const recomp::config::ConfigValueVariant& value, uint32_t fallback) {
        if (const uint32_t *v = std::get_if<uint32_t>(&value))
            return *v;
        return fallback;
    }

    Language console_language() {
        static int cached = -1;
        if (cached < 0) {
            cached = (int)Language::English;
            u64 code = 0;
            SetLanguage lang;
            if (R_SUCCEEDED(setInitialize())) {
                if (R_SUCCEEDED(setGetSystemLanguage(&code)) && R_SUCCEEDED(setMakeLanguage(code, &lang))) {
                    if (lang == SetLanguage_DE)
                        cached = (int)Language::German;
                    else if (lang == SetLanguage_FR || lang == SetLanguage_FRCA)
                        cached = (int)Language::French;
                    else if (lang == SetLanguage_ES || lang == SetLanguage_ES419)
                        cached = (int)Language::Spanish;
                }
                setExit();
            }
        }
        return (Language)cached;
    }

    // The bank the game should read now.
    uint32_t wanted_bank() {
        Language lang = (Language)chosen.load();
        if (lang == Language::Auto)
            lang = console_language();
        if (lang == Language::German && german_at != 0)
            return german_at;
        if (lang == Language::French && french_at != 0)
            return french_at;
        if (lang == Language::Spanish && spanish_at != 0)
            return spanish_at;
        return UsBank;
    }
}

void nx_language_add_option(recomp::config::Config& general) {
    find_eu_roms();
    if (eu_rom.empty() && es_rom.empty())
        return;
    if (!eu_rom.empty())
        printf("[nx] European ROM for its languages: %s\n", eu_rom.string().c_str());
    if (!es_rom.empty()) {
        printf("[nx] Spanish from a fan translation (PacoChan's): %s\n", es_rom.string().c_str());
        language_options.push_back(spanish_option);
    }
    general.add_enum_option(
        language_option,
        "Language",
        es_rom.empty()
            ? "The language of the game's text, from the European ROM beside the game. <recomp-color primary>Auto"
              "</recomp-color> follows the console's language (German or French, otherwise English). Pictures with "
              "words in them stay in English."
            : "The language of the game's text, from the European ROM beside the game (Spanish from PacoChan's fan "
              "translation). <recomp-color primary>Auto</recomp-color> follows the console's language (German, "
              "French or Spanish, otherwise English). Pictures with words in them stay in English.",
        language_options,
        (uint32_t)Language::Auto);
    general.add_option_change_callback(language_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
            recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary)
                chosen.store(as_enum(cur_value, (uint32_t)Language::Auto));
        });
}

// The game's RDRAM, for the other parts of the port that read the game's state (nx_textures.cpp); null until it runs.
uint8_t *nx_game_rdram() {
    return game_rdram;
}

// The fan translation's Spanish bank, added past the ROM's end as the others, and its font and widths (on_init).
static void add_spanish() {
    if (es_rom.empty())
        return;
    const uint32_t size = EuFrench - EuGerman;
    const std::vector<uint8_t> es = read_rom_range(es_rom, EuGerman, size);
    const std::span<const uint8_t> own = recomp::get_rom();
    if (es.size() != size || be32(es, 0) != MessageCount || own.size() < UsBank + 8
        || be32(own, UsBank) != MessageCount) {
        printf("[nx] Spanish not used: its bank is not where the fan translation has it\n");
        return;
    }
    const size_t at = std::max<size_t>(AddedAt, (own.size() + 15) & ~(size_t)15);
    std::vector<uint8_t> rom(at + size, 0);
    std::memcpy(rom.data(), own.data(), own.size());
    std::memcpy(rom.data() + at, es.data(), size);
    recomp::set_rom_contents(std::move(rom));
    spanish_at = (uint32_t)at;
    printf("[nx] Spanish messages (PacoChan's fan translation) added at 0x%X\n", spanish_at);
    const std::vector<uint8_t> root = read_rom_range(es_rom, EuMainFs, 8);
    if (root.size() != 8)
        return;
    const uint32_t dir = EuMainFs + be32(root, 4 + 4 * EuFontDir);
    const std::vector<uint8_t> entries = read_rom_range(es_rom, dir, 4 + 4 * (EuFontFile + 2));
    if (entries.size() != 4 + 4 * (EuFontFile + 2) || be32(entries, 0) <= EuFontFile + 1)
        return;
    const uint32_t from = dir + be32(entries, 4 + 4 * EuFontFile);
    const uint32_t to = dir + be32(entries, 4 + 4 * (EuFontFile + 1));
    if (to <= from || to - from >= 0x10000)
        return;
    const uint32_t start = from & ~3u, skip = from - start;
    const std::vector<uint8_t> words = read_rom_range(es_rom, start, (to - start + 3) & ~3u);
    const std::vector<uint8_t> widths = read_rom_range(es_rom, EuWidths, WidthsSize);
    if (words.size() > skip)
        nx_glyphs_spanish_font(std::span<const uint8_t>(words).subspan(skip), widths);
}

// The game entry's on_init_callback (main.cpp): after the runtime loaded the North American ROM, before the game runs.
void nx_language_on_init(uint8_t *rdram, recomp_context *) {
    game_rdram = rdram;
    // A restart (recomp::restart_game) loads the stored ROM again, without the added banks: add them again.
    german_at = french_at = spanish_at = 0;
    if (eu_rom.empty()) {
        add_spanish();
        return;
    }
    // Only the two banks: the rest of the European ROM is not needed.
    const std::vector<uint8_t> eu = read_rom_range(eu_rom, EuGerman, EuBanksEnd - EuGerman);
    const std::span<const uint8_t> own = recomp::get_rom();
    if (eu.size() != EuBanksEnd - EuGerman || own.size() < UsBank + 8 || own.size() > AddedAt
        || be32(own, UsBank) != MessageCount || be32(eu, 0) != MessageCount
        || be32(eu, EuFrench - EuGerman) != MessageCount) {
        printf("[nx] European ROM not used: its message banks are not where Mario Party (Europe) has them\n");
        return;
    }
    const uint32_t german_size = EuFrench - EuGerman, french_size = EuBanksEnd - EuFrench;
    std::vector<uint8_t> rom(AddedAt + german_size + french_size, 0);
    std::memcpy(rom.data(), own.data(), own.size());
    std::memcpy(rom.data() + AddedAt, eu.data(), german_size + french_size);
    recomp::set_rom_contents(std::move(rom));
    german_at = AddedAt;
    french_at = AddedAt + german_size;
    printf("[nx] German and French messages added at 0x%X and 0x%X\n", german_at, french_at);
    add_spanish();

    // The font and widths for German and French. The file's packed size is not stored: up to the next file's start.
    const std::vector<uint8_t> root = read_rom_range(eu_rom, EuMainFs, 8);
    if (root.size() == 8) {
        const uint32_t dir = EuMainFs + be32(root, 4 + 4 * EuFontDir);
        const std::vector<uint8_t> entries = read_rom_range(eu_rom, dir, 4 + 4 * (EuFontFile + 2));
        if (entries.size() == 4 + 4 * (EuFontFile + 2) && be32(entries, 0) > EuFontFile + 1) {
            const uint32_t from = dir + be32(entries, 4 + 4 * EuFontFile);
            const uint32_t to = dir + be32(entries, 4 + 4 * (EuFontFile + 1));
            if (to > from && to - from < 0x10000) {
                // Files are not word-aligned: read from the word before and skip to the file.
                const uint32_t start = from & ~3u, skip = from - start;
                const std::vector<uint8_t> words = read_rom_range(eu_rom, start, (to - start + 3) & ~3u);
                const std::vector<uint8_t> widths = read_rom_range(eu_rom, EuWidths, WidthsSize);
                if (words.size() > skip)
                    nx_glyphs_european_font(std::span<const uint8_t>(words).subspan(skip), widths);
            }
        }
    }
}

// From the input poll, on the game's thread: points the message module at the chosen bank once it has read one.
void nx_language_poll() {
    if (game_rdram == nullptr || (german_at == 0 && spanish_at == 0))
        return;
    const u64 now = armGetSystemTick();
    if (armTicksToNs(now - last_check) < 100000000ull)
        return;
    last_check = now;
    uint8_t *rdram = game_rdram;
    const uint32_t base = (uint32_t)MEM_W(0, BankBase);
    const uint32_t table = (uint32_t)MEM_W(0, BankTable);
    if ((base != UsBank && base != german_at && base != french_at && base != spanish_at) || (table >> 24) != 0x80
        || (uint32_t)MEM_W(0, BankCount) != MessageCount)
        return; // not read yet, or not the module's
    const uint32_t want = wanted_bank();
    nx_glyphs_european_letters(want == spanish_at ? 2 : want != UsBank ? 1 : 0);
    if (base == want)
        return;
    const std::span<const uint8_t> rom = recomp::get_rom();
    for (uint32_t i = 0; i < MessageCount; i++)
        MEM_W(i * 4, (gpr)(int32_t)table) = (int32_t)be32(rom, want + 4 + i * 4);
    MEM_W(0, BankBase) = (int32_t)want;
    printf("[nx] messages: %s\n", want == german_at ? "German" : want == french_at ? "French"
        : want == spanish_at ? "Spanish" : "English");
}

// The menus' language (RecompFrontend's ui_i18n.cpp): the language the game's text is in, 0 English, 1 German,
// 2 French. English until the European ROM's banks are added.
extern "C" int nx_menu_language() {
    const uint32_t bank = wanted_bank();
    if (german_at != 0 && bank == german_at)
        return 1;
    if (french_at != 0 && bank == french_at)
        return 2;
    if (spanish_at != 0 && bank == spanish_at)
        return 3;
    return 0;
}
