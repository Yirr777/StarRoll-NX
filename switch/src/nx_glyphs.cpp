// Button prompts. The game's messages draw the N64 controller's buttons as glyphs of its own font (A, B, the four C
// buttons, Z, the Control Stick, Start, R, beside the coin and the star): one file of the game's file system, 16
// glyphs of 10x12 pixels, 8 bits a pixel, over a palette of 72 RGBA5551 colours, which the game keeps in RAM and copies
// into each message as it draws it. A texture pack cannot swap them, since every message's texture holds them among
// its own words. So the glyphs are drawn over in RAM: our own pixel art (below; no picture of Nintendo's), matched to
// the nearest colours of the game's own palette on the console, written into the font where the game keeps it, and the
// game's glyphs put back when they are wanted again.
//
// Which glyphs: nx_prompts_wanted (nx_textures.cpp), as Party Board NX (MP4) chooses them: a Switch controller's for a
// Switch controller, a GameCube controller's for one on Nintendo's adapter, the game's own for Nintendo Switch
// Online's N64 controller or with General > Button Prompts on Original; for the controller of the player whose turn it
// is on a board, port 1's elsewhere. A message already on screen keeps the glyphs it was drawn with.
//
// The Switch glyphs follow Nintendo Switch Online's N64 mapping (nx_input.cpp): A and B are A and B, the C buttons the
// right stick's four ways, Z is ZL, the Control Stick the left stick, Start +, R is R.

#include <switch.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

uint8_t *nx_game_rdram();          // nx_language.cpp
std::string nx_prompts_wanted();   // nx_textures.cpp: "switch", "gamecube" or "" (the game's own)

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
    std::string applied = "";    // the glyphs in RAM now: "" the game's own
    u64 last_look = 0;

    uint8_t byte_at(const uint8_t *ram, uint32_t addr) { return ram[(addr - 0x80000000u) ^ 3]; }
    void set_byte(uint8_t *ram, uint32_t addr, uint8_t v) { ram[(addr - 0x80000000u) ^ 3] = v; }
    uint32_t word_at(const uint8_t *ram, uint32_t addr) { return *(const uint32_t *)(ram + (addr - 0x80000000u)); }

    bool header_at(const uint8_t *ram, uint32_t addr) {
        return word_at(ram, addr) == HeaderWords[0] && word_at(ram, addr + 4) == HeaderWords[1]
               && word_at(ram, addr + 8) == HeaderWords[2];
    }

    // The game's palette as RGB, entry 0 the see-through one.
    void read_palette(const uint8_t *ram, Rgb out[PaletteColors], bool opaque[PaletteColors]) {
        for (uint32_t i = 0; i < PaletteColors; i++) {
            const uint32_t a = font_at + PaletteAt + 2 * i;
            const uint16_t v = (uint16_t)(byte_at(ram, a) << 8 | byte_at(ram, a + 1));
            out[i] = { (uint8_t)(((v >> 11) & 31) * 255 / 31), (uint8_t)(((v >> 6) & 31) * 255 / 31),
                       (uint8_t)(((v >> 1) & 31) * 255 / 31) };
            opaque[i] = (v & 1) != 0;
        }
    }

    void write_set(uint8_t *ram, const std::string& set) {
        const uint32_t glyphs = font_at + GlyphsAt + FirstSlot * GlyphBytes;
        if (set.empty()) {
            for (int i = 0; i < Slots * GlyphBytes; i++)
                set_byte(ram, glyphs + i, original[i]);
            return;
        }
        Rgb pal[PaletteColors];
        bool opaque[PaletteColors];
        read_palette(ram, pal, opaque);
        const Art *art = set == "gamecube" ? gamecube_art : switch_art;
        for (int s = 0; s < Slots; s++) {
            const bool keep = (s + FirstSlot == CoinSlot) || (s + FirstSlot == StarSlot) || art[s][0] == nullptr;
            for (int y = 0; y < GlyphH; y++) {
                for (int x = 0; x < GlyphW; x++) {
                    const int at = s * GlyphBytes + y * GlyphW + x;
                    uint8_t index = original[at];
                    if (!keep) {
                        const char c = art[s][y][x];
                        index = 0;
                        if (c != '.') {
                            const Rgb want = colour_of(c);
                            int best = -1, best_d = 1 << 30;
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
                            index = best < 0 ? 0 : (uint8_t)best;
                        }
                    }
                    set_byte(ram, glyphs + at, index);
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

// From the game's input poll, on the game's thread: finds the font, then keeps its button glyphs the wanted ones.
void nx_glyphs_poll() {
    uint8_t *ram = nx_game_rdram();
    if (ram == nullptr)
        return;
    if (font_at != 0 && !header_at(ram, font_at)) {
        printf("[nx] button glyphs: the font left 0x%08X\n", font_at);
        font_at = 0; // freed or moved: found again below, with the game's own glyphs
    }
    if (font_at == 0) {
        const u64 now = armGetSystemTick();
        if (armTicksToNs(now - last_look) < 1000000000ull)
            return; // looked a second ago
        last_look = now;
        font_at = find_font(ram);
        if (font_at == 0)
            return;
        const uint32_t glyphs = font_at + GlyphsAt + FirstSlot * GlyphBytes;
        for (int i = 0; i < Slots * GlyphBytes; i++)
            original[i] = byte_at(ram, glyphs + i);
        applied = "";
        printf("[nx] button glyphs: font at 0x%08X\n", font_at);
    }
    const std::string want = nx_prompts_wanted();
    if (want == applied)
        return;
    write_set(ram, want);
    applied = want;
    printf("[nx] button glyphs: %s\n", want.empty() ? "the game's own" : want.c_str());
}
