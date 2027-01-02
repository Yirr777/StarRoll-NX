// Button prompts. The game's messages draw the N64 controller's buttons as glyphs of its own font (A, B, the four C
// buttons, Z, the Control Stick, Start, R, beside the coin and the star): one file of the game's file system, 16
// glyphs of 10x12 pixels, 8 bits a pixel, over a palette of 72 RGBA5551 colours, which the game keeps in RAM and copies
// into each message as it draws it. A texture pack cannot swap them, since every message's texture holds them among
// its own words. So the glyphs are drawn over: our own pixel art (below; no picture of Nintendo's), matched to the
// nearest colours of the game's own palette on the console. The game reads the font from the ROM again for each
// message, so it is drawn over there: before the game starts (nx_game_on_init) the font (mainfs dir 0, file 122,
// LZSS-packed in the ROM) is unpacked and added, unpacked, past the end of the ROM the game reads, and its entry in the
// file system's table pointed at it; the glyphs are then written into that copy, and into the one in RAM if the game
// holds one, whenever the wanted ones change (the game's own glyphs written back for Original).
//
// Which glyphs: nx_prompts_wanted (nx_textures.cpp), as Party Board NX (MP4) chooses them: a Switch controller's for a
// Switch controller, a GameCube controller's for one on Nintendo's adapter, the game's own for Nintendo Switch
// Online's N64 controller or with General > Button Prompts on Original; for the controller of the player whose turn it
// is on a board, port 1's elsewhere. A message already on screen keeps the glyphs it was drawn with.
//
// The Switch glyphs follow Nintendo Switch Online's N64 mapping (nx_input.cpp): A and B are A and B, the C buttons the
// right stick's four ways, Z is ZL, the Control Stick the left stick, Start +, R is R.
//
// The letters with accents, for German and French (nx_language.cpp). The same font file holds the message letters
// past its button glyphs: 208 glyphs of 10x12 pixels, 4 bits a pixel, for the characters 0x30 to 0xFF, at the offset
// in its third header word (0x81C); each character's width is in a table of the game's (0x800C5E34). The North
// American font has no glyphs for the letters with accents (ä ö ü ß é è à ç ...), blank, and the table gives them 10
// pixels: a German or French message showed a gap for each. The European ROM loads another font for German and French
// (mainfs dir 0, file 123: the same header and button glyphs, letters with accents and some redrawn) and has a width
// table with their widths. So with German or French chosen its letters are written into the font's copy in the ROM and
// into the one in RAM, and its widths into the table; with English the North American ones go back.

#include <switch.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "recomp.h"
#include "librecomp/game.hpp"

uint8_t *nx_game_rdram();          // nx_language.cpp
std::string nx_prompts_wanted();   // nx_textures.cpp: "switch", "gamecube" or "" (the game's own)
void nx_language_on_init(uint8_t *rdram, recomp_context *ctx); // nx_language.cpp
void nx_images_add(std::vector<uint8_t>& rom);                   // nx_images.cpp
void nx_images_poll(uint8_t *ram, const std::string& want);      // nx_images.cpp

namespace {
    constexpr int GlyphW = 10, GlyphH = 12, GlyphBytes = GlyphW * GlyphH;
    constexpr int FirstSlot = 1, Slots = 12; // A B C-Up C-Right C-Left C-Down Z Stick Coin Star Start R
    constexpr int CoinSlot = 9, StarSlot = 10;
    constexpr uint32_t RdramSize = 0x800000;
    // The font file's header: three words, the palette's offset, the glyphs' and the next part's.
    constexpr uint32_t HeaderWords[3] = { 0x0000000C, 0x0000009C, 0x0000081C };
    constexpr uint32_t PaletteAt = 0x0C, PaletteColors = 72, GlyphsAt = 0x9C;

    struct Rgb { uint8_t r, g, b; };

    // The art's colours, by letter; '.' is see-through.
    Rgb colour_of(char c) {
        switch (c) {
            case 'k': return {20, 20, 24};     // outline
            case 'd': return {58, 58, 68};     // a Switch button's face
            case 'm': return {110, 110, 120};  // a stick's rim
            case 'l': return {180, 180, 186};
            case 'w': return {255, 255, 255};
            case 'G': return {0, 200, 40};     // GameCube A
            case 'g': return {0, 100, 20};
            case 'R': return {220, 40, 40};    // GameCube B
            case 'r': return {130, 20, 20};
            case 'Y': return {255, 210, 40};   // GameCube C stick
            case 'y': return {160, 110, 0};
            case 'P': return {150, 140, 210};  // GameCube Z
            case 'p': return {70, 60, 120};
            default: return {255, 0, 255};
        }
    }

    using Art = const char *[GlyphH];

    // A Switch controller's buttons. Slot order: A B C-Up C-Right C-Left C-Down Z Stick (Coin Star) Start R.
    const Art switch_art[Slots] = {
        { "..........", "...kkkk...", "..kddddk..", ".kddwwddk.", ".kdwddwdk.", ".kdwddwdk.",
          ".kdwwwwdk.", ".kdwddwdk.", ".kdwddwdk.", "..kddddk..", "...kkkk...", ".........." },  // A
        { "..........", "...kkkk...", "..kddddk..", ".kdwwwddk.", ".kdwddwdk.", ".kdwwwddk.",
          ".kdwddwdk.", ".kdwddwdk.", ".kdwwwddk.", "..kddddk..", "...kkkk...", ".........." },  // B
        { "..........", "...kkkk...", "..kmmmmk..", ".kmddddmk.", ".kmdwwdmk.", ".kmwwwwmk.",
          ".kmdwwdmk.", ".kmdwwdmk.", ".kmddddmk.", "..kmmmmk..", "...kkkk...", ".........." },  // C-Up
        { "..........", "...kkkk...", "..kmmmmk..", ".kmddddmk.", ".kmddwdmk.", ".kmwwwwmk.",
          ".kmwwwwmk.", ".kmddwdmk.", ".kmddddmk.", "..kmmmmk..", "...kkkk...", ".........." },  // C-Right
        { "..........", "...kkkk...", "..kmmmmk..", ".kmddddmk.", ".kmdwddmk.", ".kmwwwwmk.",
          ".kmwwwwmk.", ".kmdwddmk.", ".kmddddmk.", "..kmmmmk..", "...kkkk...", ".........." },  // C-Left
        { "..........", "...kkkk...", "..kmmmmk..", ".kmddddmk.", ".kmdwwdmk.", ".kmdwwdmk.",
          ".kmwwwwmk.", ".kmdwwdmk.", ".kmddddmk.", "..kmmmmk..", "...kkkk...", ".........." },  // C-Down
        { "..........", "..........", ".kkkkkkkk.", "kddddddddk", "kwwwdwdddk", "kddwdwdddk",
          "kdwddwdddk", "kwdddwdddk", "kwwwdwwwdk", "kddddddddk", ".kkkkkkkk.", ".........." },  // ZL
        { "..........", "...kkkk...", "..kmmmmk..", ".kmddddmk.", ".kmdwddmk.", ".kmdwddmk.",
          ".kmdwddmk.", ".kmdwwwmk.", ".kmddddmk.", "..kmmmmk..", "...kkkk...", ".........." },  // left stick
        {}, {},                                                                                     // coin, star
        { "..........", "...kkkk...", "..kddddk..", ".kddwwddk.", ".kddwwddk.", ".kwwwwwwk.",
          ".kwwwwwwk.", ".kddwwddk.", ".kddwwddk.", "..kddddk..", "...kkkk...", ".........." },  // +
        { "..........", "..........", ".kkkkkkkk.", "kddddddddk", "kdddwwdddk", "kdddwdwddk",
          "kdddwwdddk", "kdddwdwddk", "kdddwdwddk", "kddddddddk", ".kkkkkkkk.", ".........." },  // R
    };

    // A GameCube controller's: the green A, the red B, the yellow C stick, the purple Z, the grey stick, Start and R.
    const Art gamecube_art[Slots] = {
        { "..........", "...gggg...", "..gGGGGg..", ".gGGwwGGg.", ".gGwGGwGg.", ".gGwGGwGg.",
          ".gGwwwwGg.", ".gGwGGwGg.", ".gGwGGwGg.", "..gGGGGg..", "...gggg...", ".........." },  // A
        { "..........", "...rrrr...", "..rRRRRr..", ".rRwwwRRr.", ".rRwRRwRr.", ".rRwwwRRr.",
          ".rRwRRwRr.", ".rRwRRwRr.", ".rRwwwRRr.", "..rRRRRr..", "...rrrr...", ".........." },  // B
        { "..........", "...yyyy...", "..yYYYYy..", ".yYYYYYYy.", ".yYYkkYYy.", ".yYkkkkYy.",
          ".yYYkkYYy.", ".yYYkkYYy.", ".yYYYYYYy.", "..yYYYYy..", "...yyyy...", ".........." },  // C-Up
        { "..........", "...yyyy...", "..yYYYYy..", ".yYYYYYYy.", ".yYYYkYYy.", ".yYkkkkYy.",
          ".yYkkkkYy.", ".yYYYkYYy.", ".yYYYYYYy.", "..yYYYYy..", "...yyyy...", ".........." },  // C-Right
        { "..........", "...yyyy...", "..yYYYYy..", ".yYYYYYYy.", ".yYYkYYYy.", ".yYkkkkYy.",
          ".yYkkkkYy.", ".yYYkYYYy.", ".yYYYYYYy.", "..yYYYYy..", "...yyyy...", ".........." },  // C-Left
        { "..........", "...yyyy...", "..yYYYYy..", ".yYYYYYYy.", ".yYYkkYYy.", ".yYYkkYYy.",
          ".yYkkkkYy.", ".yYYkkYYy.", ".yYYYYYYy.", "..yYYYYy..", "...yyyy...", ".........." },  // C-Down
        { "..........", "..........", ".pppppppp.", "pPPPPPPPPp", "pPPwwwwPPp", "pPPPPPwPPp",
          "pPPPPwPPPp", "pPPPwPPPPp", "pPPwwwwPPp", "pPPPPPPPPp", ".pppppppp.", ".........." },  // Z
        { "..........", "...kkkk...", "..kllllk..", ".kllmmllk.", ".klmddmlk.", ".klmddmlk.",
          ".klmddmlk.", ".klmddmlk.", ".kllmmllk.", "..kllllk..", "...kkkk...", ".........." },  // stick
        {}, {},                                                                                     // coin, star
        { "..........", "...kkkk...", "..kmmmmk..", ".kmmwwwmk.", ".kmwmmmmk.", ".kmmwwmmk.",
          ".kmmmmwmk.", ".kmmmmwmk.", ".kmwwwmmk.", "..kmmmmk..", "...kkkk...", ".........." },  // Start
        { "..........", "..........", ".kkkkkkkk.", "kmmmmmmmmk", "kmmmwwmmmk", "kmmmwmwmmk",
          "kmmmwwmmmk", "kmmmwmwmmk", "kmmmwmwmmk", "kmmmmmmmmk", ".kkkkkkkk.", ".........." },  // R
    };

    uint32_t font_at = 0;        // the font's RAM address (0x80xxxxxx), 0 while not found
    uint8_t original[Slots * GlyphBytes];
    uint8_t palette_bytes[PaletteColors * 2];
    bool have_font = false;      // the font was read from the ROM (original and palette_bytes hold it)
    size_t rom_glyphs = 0;       // where the added copy's glyph slot 1 is in the ROM, 0 if not added
    size_t rom_font = 0;         // where the added copy starts in the ROM, 0 if not added

    // The letters with accents: the font's letters and the width table, North American and European.
    constexpr uint32_t LettersAt = 0x81C;
    constexpr uint32_t WidthTable = 0x800C5E34, WidthTableRom = 0xC6A34, Widths = 0x100;
    std::vector<uint8_t> us_letters, eu_letters, es_letters; // es: the Spanish fan translation's (nx_language.cpp)
    uint8_t us_widths[Widths], eu_widths[Widths], es_widths[Widths];
    int want_european = 0;       // 0 North American, 1 European (German or French), 2 Spanish
    int applied_european = -1;   // the letters written now, as want_european; -1 none yet
    std::string applied = "?";   // the glyphs written now: "" the game's own, "?" none yet
    u64 last_look = 0;

    constexpr uint32_t MainFs = 0x31C7E0; // the North American ROM's file system
    constexpr uint32_t FontDir = 0, FontFile = 122;

    uint32_t be32(std::span<const uint8_t> b, size_t at) {
        return (uint32_t)b[at] << 24 | (uint32_t)b[at + 1] << 16 | (uint32_t)b[at + 2] << 8 | b[at + 3];
    }

    // The file system's LZSS (DecodeData's type 1): flag bytes, 1 KiB window from 0x3BE.
    std::vector<uint8_t> unpack_lz(std::span<const uint8_t> src, size_t at, size_t size) {
        std::vector<uint8_t> out;
        out.reserve(size);
        uint8_t win[1024] = {};
        size_t wp = 0x3BE, i = at;
        while (out.size() < size && i < src.size()) {
            const uint8_t flags = src[i++];
            for (int bit = 0; bit < 8 && out.size() < size && i < src.size(); bit++) {
                if (flags & (1 << bit)) {
                    const uint8_t c = src[i++];
                    out.push_back(c);
                    win[wp] = c;
                    wp = (wp + 1) & 0x3FF;
                } else {
                    if (i + 1 >= src.size())
                        return {};
                    const uint8_t b1 = src[i], b2 = src[i + 1];
                    i += 2;
                    const size_t off = b1 | ((b2 & 0xC0) << 2), n = (b2 & 0x3F) + 3;
                    for (size_t k = 0; k < n && out.size() < size; k++) {
                        const uint8_t c = win[(off + k) & 0x3FF];
                        out.push_back(c);
                        win[wp] = c;
                        wp = (wp + 1) & 0x3FF;
                    }
                }
            }
        }
        return out;
    }

    uint8_t byte_at(const uint8_t *ram, uint32_t addr) { return ram[(addr - 0x80000000u) ^ 3]; }
    void set_byte(uint8_t *ram, uint32_t addr, uint8_t v) { ram[(addr - 0x80000000u) ^ 3] = v; }
    uint32_t word_at(const uint8_t *ram, uint32_t addr) { return *(const uint32_t *)(ram + (addr - 0x80000000u)); }

    bool header_at(const uint8_t *ram, uint32_t addr) {
        return word_at(ram, addr) == HeaderWords[0] && word_at(ram, addr + 4) == HeaderWords[1]
               && word_at(ram, addr + 8) == HeaderWords[2];
    }

    // The game's palette as RGB, entry 0 the see-through one.
    void read_palette(Rgb out[PaletteColors], bool opaque[PaletteColors]) {
        for (uint32_t i = 0; i < PaletteColors; i++) {
            const uint16_t v = (uint16_t)(palette_bytes[2 * i] << 8 | palette_bytes[2 * i + 1]);
            out[i] = { (uint8_t)(((v >> 11) & 31) * 255 / 31), (uint8_t)(((v >> 6) & 31) * 255 / 31),
                       (uint8_t)(((v >> 1) & 31) * 255 / 31) };
            opaque[i] = (v & 1) != 0;
        }
    }

    // The glyph slots 1-12 of a set: the game's own for "".
    void build_set(const std::string& set, uint8_t out[Slots * GlyphBytes]) {
        std::memcpy(out, original, Slots * GlyphBytes);
        if (set.empty())
            return;
        Rgb pal[PaletteColors];
        bool opaque[PaletteColors];
        read_palette(pal, opaque);
        const Art *art = set == "gamecube" ? gamecube_art : switch_art;
        for (int s = 0; s < Slots; s++) {
            if ((s + FirstSlot == CoinSlot) || (s + FirstSlot == StarSlot) || art[s][0] == nullptr)
                continue;
            for (int y = 0; y < GlyphH; y++) {
                for (int x = 0; x < GlyphW; x++) {
                    const char c = art[s][y][x];
                    uint8_t index = 0;
                    if (c != '.') {
                        const Rgb want = colour_of(c);
                        int best = 0, best_d = 1 << 30;
                        for (uint32_t i = 1; i < PaletteColors; i++) {
                            if (!opaque[i])
                                continue;
                            const int dr = pal[i].r - want.r, dg = pal[i].g - want.g, db = pal[i].b - want.b;
                            const int d = 3 * dr * dr + 4 * dg * dg + 2 * db * db;
                            if (d < best_d) {
                                best_d = d;
                                best = (int)i;
                            }
                        }
                        index = (uint8_t)best;
                    }
                    out[s * GlyphBytes + y * GlyphW + x] = index;
                }
            }
        }
    }

    // Finds the font in RAM: the game loads it at boot and keeps it.
    uint32_t find_font(const uint8_t *ram) {
        for (uint32_t off = 0x1000; off + 0x900 < RdramSize; off += 4) {
            if (*(const uint32_t *)(ram + off) == HeaderWords[0] && header_at(ram, 0x80000000u + off))
                return 0x80000000u + off;
        }
        return 0;
    }
}

// The game entry's on_init_callback (main.cpp): the languages' banks first (nx_language.cpp), then the font's copy.
void nx_game_on_init(uint8_t *rdram, recomp_context *ctx) {
    nx_language_on_init(rdram, ctx);
    // A restart (recomp::restart_game) loads the stored ROM again: everything is added again.
    have_font = false;
    rom_glyphs = 0;
    rom_font = 0;
    us_letters.clear();
    applied_european = -1;
    font_at = 0;
    applied = "?";
    const std::span<const uint8_t> rom = recomp::get_rom();
    if (rom.size() < MainFs + 8 || be32(rom, MainFs) == 0 || be32(rom, MainFs) > 200)
        return;
    const uint32_t dir = MainFs + be32(rom, MainFs + 4 + 4 * FontDir);
    if (dir + 4 + 4 * (FontFile + 1) > rom.size() || be32(rom, dir) <= FontFile)
        return;
    const size_t entry = dir + 4 + 4 * FontFile;
    const uint32_t file = dir + be32(rom, entry);
    if (file + 8 > rom.size())
        return;
    const uint32_t size = be32(rom, file), comp = be32(rom, file + 4);
    std::vector<uint8_t> font;
    if (comp == 0 && file + 8 + size <= rom.size())
        font.assign(rom.begin() + file + 8, rom.begin() + file + 8 + size);
    else if (comp == 1)
        font = unpack_lz(rom, file + 8, size);
    if (font.size() != size || size < GlyphsAt + 16 * GlyphBytes
        || be32(font, 0) != HeaderWords[0] || be32(font, 4) != HeaderWords[1] || be32(font, 8) != HeaderWords[2]) {
        printf("[nx] button glyphs: the font is not where Mario Party (USA) has it\n");
        return;
    }
    std::memcpy(original, font.data() + GlyphsAt + FirstSlot * GlyphBytes, Slots * GlyphBytes);
    std::memcpy(palette_bytes, font.data() + PaletteAt, sizeof(palette_bytes));
    have_font = true;
    // The copy: its file header (size, not packed) and the font, at the next 64 KiB past the ROM's end.
    const size_t at = (rom.size() + 0xFFFF) & ~(size_t)0xFFFF;
    std::vector<uint8_t> out(at + 8 + ((size + 15) & ~15u), 0);
    std::memcpy(out.data(), rom.data(), rom.size());
    const uint32_t rel = (uint32_t)(at - dir);
    out[entry] = rel >> 24; out[entry + 1] = rel >> 16; out[entry + 2] = rel >> 8; out[entry + 3] = rel;
    out[at] = size >> 24; out[at + 1] = size >> 16; out[at + 2] = size >> 8; out[at + 3] = size;
    std::memcpy(out.data() + at + 8, font.data(), size);
    nx_images_add(out);
    recomp::set_rom_contents(std::move(out));
    rom_glyphs = at + 8 + GlyphsAt + FirstSlot * GlyphBytes;
    rom_font = at + 8;
    us_letters.assign(font.begin() + LettersAt, font.end());
    if (WidthTableRom + Widths <= rom.size())
        std::memcpy(us_widths, rom.data() + WidthTableRom, Widths);
    else
        us_letters.clear();
    printf("[nx] button glyphs: font added to the ROM at 0x%zX\n", at);
}

// From the game's input poll, on the game's thread: keeps the button glyphs the wanted ones, in the ROM's copy of the
// font and in the game's RAM copy when it holds one.
void nx_glyphs_poll() {
    uint8_t *ram = nx_game_rdram();
    if (ram == nullptr)
        return;
    {
        // The overlay playing (omOvlGotoEx's, 0x800F09F4), logged on each change so the [perf] lines say which scene
        // they measure.
        static int32_t last_overlay = -1;
        const int32_t overlay = *reinterpret_cast<const int32_t *>(ram + (0x800F09F4 - 0x80000000));
        if (overlay != last_overlay) {
            last_overlay = overlay;
            printf("[scene] overlay 0x%02X\n", unsigned(overlay));
        }
    }
    if (!have_font)
        return;
    const std::string want = nx_prompts_wanted();
    nx_images_poll(ram, want);
    if (font_at != 0 && !header_at(ram, font_at))
        font_at = 0; // freed: the next one comes from the ROM, already with the wanted glyphs
    bool ram_new = false;
    if (font_at == 0) {
        const u64 now = armGetSystemTick();
        if (armTicksToNs(now - last_look) >= 1000000000ull) {
            last_look = now;
            font_at = find_font(ram);
            ram_new = font_at != 0;
            if (ram_new)
                printf("[nx] button glyphs: font in RAM at 0x%08X\n", font_at);
        }
    }
    const std::vector<uint8_t>& wanted = want_european == 2 ? es_letters : want_european == 1 ? eu_letters : us_letters;
    const bool letters = !us_letters.empty() && wanted.size() == us_letters.size()
                         && (ram_new || want_european != applied_european);
    if (letters) {
        const std::vector<uint8_t>& src = wanted;
        const uint8_t *widths = want_european == 2 ? es_widths : want_european == 1 ? eu_widths : us_widths;
        const std::span<const uint8_t> rom = recomp::get_rom();
        if (rom_font != 0 && rom_font + LettersAt + src.size() <= rom.size())
            std::memcpy(const_cast<uint8_t *>(rom.data()) + rom_font + LettersAt, src.data(), src.size());
        if (font_at != 0)
            for (size_t i = 0; i < src.size(); i++)
                set_byte(ram, font_at + LettersAt + i, src[i]);
        for (uint32_t i = 0; i < Widths; i++)
            set_byte(ram, WidthTable + i, widths[i]);
        if (want_european != applied_european)
            printf("[nx] letters: %s\n", want_european == 2 ? "Spanish (fan translation)"
                : want_european ? "European, with accents" : "North American");
        applied_european = want_european;
    }
    if (want == applied && !ram_new)
        return;
    uint8_t glyphs[Slots * GlyphBytes];
    build_set(want, glyphs);
    if (rom_glyphs != 0) {
        const std::span<const uint8_t> rom = recomp::get_rom();
        if (rom_glyphs + sizeof(glyphs) <= rom.size())
            std::memcpy(const_cast<uint8_t *>(rom.data()) + rom_glyphs, glyphs, sizeof(glyphs));
    }
    if (font_at != 0) {
        const uint32_t at = font_at + GlyphsAt + FirstSlot * GlyphBytes;
        for (size_t i = 0; i < sizeof(glyphs); i++)
            set_byte(ram, at + i, glyphs[i]);
    }
    if (want != applied)
        printf("[nx] button glyphs: %s\n", want.empty() ? "the game's own" : want.c_str());
    applied = want;
}

// From nx_language.cpp's on_init: the European ROM's font for German and French (its file as the file system stores
// it: size, packing, data) and its width table. Kept only when the font's header and size are the North American one's.
void nx_glyphs_european_font(std::span<const uint8_t> file, std::span<const uint8_t> widths) {
    eu_letters.clear();
    if (file.size() < 8 || widths.size() < Widths)
        return;
    const uint32_t size = be32(file, 0), comp = be32(file, 4);
    std::vector<uint8_t> font;
    if (comp == 0 && 8 + size <= file.size())
        font.assign(file.begin() + 8, file.begin() + 8 + size);
    else if (comp == 1)
        font = unpack_lz(file, 8, size);
    if (font.size() != size || size <= LettersAt || be32(font, 0) != HeaderWords[0] || be32(font, 4) != HeaderWords[1]
        || be32(font, 8) != HeaderWords[2]) {
        printf("[nx] letters: the European font is not where Mario Party (Europe) has it\n");
        return;
    }
    eu_letters.assign(font.begin() + LettersAt, font.end());
    std::memcpy(eu_widths, widths.data(), Widths);
}

// From nx_language.cpp: the letters wanted, 0 North American (English), 1 European (German or French), 2 the Spanish
// fan translation's.
void nx_glyphs_european_letters(int letters) {
    want_european = letters;
}

// From nx_language.cpp's on_init: the Spanish fan translation's font (its file as the file system stores it) and its
// width table, kept as the European one is.
void nx_glyphs_spanish_font(std::span<const uint8_t> file, std::span<const uint8_t> widths) {
    std::vector<uint8_t> keep = eu_letters;
    uint8_t keep_widths[Widths];
    std::memcpy(keep_widths, eu_widths, Widths);
    nx_glyphs_european_font(file, widths);
    es_letters.swap(eu_letters);
    std::memcpy(es_widths, eu_widths, Widths);
    eu_letters.swap(keep);
    std::memcpy(eu_widths, keep_widths, Widths);
    if (!es_letters.empty())
        printf("[nx] letters: the Spanish fan translation's font read\n");
}
