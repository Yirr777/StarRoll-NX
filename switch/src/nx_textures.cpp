// The Switch port's texture packs, which RT64 puts ahead of the mods' ones (RecompFrontend's rt64_render_context.cpp):
//
// - Button prompts. The game draws its button glyphs as the N64 controller's (A blue, B green, the yellow C buttons,
//   Z, the red Start). Packs beside the .nro swap them for a Switch controller's, by RT64's texture hashes:
//   assets/button-prompts/switch and assets/button-prompts/gamecube (switch/art/make_button_prompts.py draws them, our
//   own art). As Party Board NX (MP4) does, the glyphs follow the controller: the Switch's for a Switch controller, the
//   GameCube's for one on Nintendo's adapter, the game's own for Nintendo Switch Online's N64 controller. General >
//   Button Prompts: Switch (that) or Original (always the game's). Whose controller: on a board the player whose turn
//   it is, elsewhere port 1's (the console's Joy-Con in handheld mode), as Party Board NX does (prompts_port).
// - HD textures (Graphics > HD Textures: Off, Docked Only, Always): every RT64 pack in textures/ beside the .nro, a
//   folder with its rt64.json or a .rtz/.zip, loaded in name order (the first wins where two replace one texture).
//   Docked Only drops them in handheld mode, where memory and the GPU are tighter, as Party Board NX does.
// - DUMP_TEXTURES=1 in env.txt: RT64 writes each texture the game loads to dump/ (TMEM and tile, its own format;
//   switch/tools/rt64_dump_to_png.py turns them into pictures named by hash), to make packs from.

#include <switch.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <variant>
#include <vector>

#include "librecomp/config.hpp"

uint8_t* nx_game_rdram(); // nx_language.cpp: the game's RDRAM, once it runs

#ifndef MP_DIR
#define MP_DIR "sdmc:/switch/" NX_APP_ID
#endif

namespace {
    enum class Prompts : uint32_t { Switch, Original };
    enum class HdTextures : uint32_t { Off, DockedOnly, Always };

    const std::string prompts_option = "nx_button_prompts";
    const std::string hd_option = "nx_hd_textures";

    const std::vector<recomp::config::ConfigOptionEnumOption> prompts_options = {
        {(uint32_t)Prompts::Switch, "Switch", "Switch"},
        {(uint32_t)Prompts::Original, "Original", "Original"},
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> hd_options = {
        {(uint32_t)HdTextures::Off, "Off", "Off"},
        {(uint32_t)HdTextures::DockedOnly, "DockedOnly", "Docked Only"},
        {(uint32_t)HdTextures::Always, "Always", "Always"},
    };

    std::atomic<uint32_t> prompts{(uint32_t)Prompts::Switch};
    std::atomic<uint32_t> hd{(uint32_t)HdTextures::DockedOnly};
    std::atomic<bool> changed{true};

    // What the last load used, to load again only when it changes.
    std::mutex state_mutex;
    std::string shown_prompts = "?"; // "switch", "gamecube" or "" (the game's own)
    bool shown_hd = false;

    bool docked() {
        return appletGetOperationMode() == AppletOperationMode_Console;
    }

    // A controller port's styles: port 1 is the console's Joy-Con in handheld mode, else each port its slot.
    u32 port_styles(int port) {
        if (port == 0 && !docked()) {
            const u32 handheld = hidGetNpadStyleSet(HidNpadIdType_Handheld);
            if (handheld != 0)
                return handheld;
        }
        return hidGetNpadStyleSet((HidNpadIdType)(HidNpadIdType_No1 + port));
    }

    // Whose controller the glyphs are drawn for, as Party Board NX (MP4) chooses: on a board the player whose turn it
    // is, if a person plays them, so in a mixed party each sees their own buttons on their turn; everywhere else
    // (minigames, menus, results) every player sees the same screen, which port 1 runs. From the game's RAM:
    // GwSystem.curPlayerIndex (0x800ED5C0 + 0x1C), GwPlayer[4] (0x800F32B0, 0x30 each: port at 3, flags at 6 with bit 0
    // for the computer), and the overlay playing (omOvlGotoEx's, 0x800F09F4): the boards 0x36-0x3D and their events
    // 0x45-0x5F.
    int prompts_port() {
        const uint8_t* ram = nx_game_rdram();
        if (ram == nullptr)
            return 0;
        auto u8_at = [&](uint32_t addr) { return ram[(addr - 0x80000000u) ^ 3]; };
        auto s16_at = [&](uint32_t addr) { return (int16_t)*(const uint16_t*)(ram + ((addr - 0x80000000u) ^ 2)); };
        auto s32_at = [&](uint32_t addr) { return *(const int32_t*)(ram + (addr - 0x80000000u)); };
        const int32_t overlay = s32_at(0x800F09F4);
        const bool board = (overlay >= 0x36 && overlay <= 0x3D) || (overlay >= 0x45 && overlay <= 0x5F);
        const int player = s16_at(0x800ED5C0 + 0x1C);
        if (!board || player < 0 || player >= 4)
            return 0;
        const uint32_t gw = 0x800F32B0 + 0x30 * player;
        const int port = u8_at(gw + 3);
        const bool computer = (u8_at(gw + 7) & 1) != 0; // flags, a u16 at 6: bit 0 is its low byte, at 7
        return computer || port < 0 || port >= 4 ? 0 : port;
    }

    std::string wanted_prompts() {
        if (prompts.load() == (uint32_t)Prompts::Original)
            return "";
        const u32 styles = port_styles(prompts_port());
        if (styles & HidNpadStyleTag_NpadGc)
            return "gamecube";
        if (styles & HidNpadStyleTag_NpadLagon)
            return "";
        return "switch";
    }

    bool wanted_hd() {
        const uint32_t mode = hd.load();
        return mode == (uint32_t)HdTextures::Always || (mode == (uint32_t)HdTextures::DockedOnly && docked());
    }

    bool is_pack(const std::filesystem::path& path) {
        std::error_code ec;
        if (std::filesystem::is_directory(path, ec))
            return std::filesystem::exists(path / "rt64.json", ec);
        std::string ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
        return ext == ".rtz" || ext == ".zip";
    }

    uint32_t as_enum(const recomp::config::ConfigValueVariant& value, uint32_t fallback) {
        if (const uint32_t* v = std::get_if<uint32_t>(&value))
            return *v;
        return fallback;
    }
}

// Whether the packs to load changed (RT64's thread asks before each frame's display lists): the settings, the
// controller the glyphs are for (prompts_port), or the dock. Checked by RT64's thread itself, ten times a second at most.
bool nx_texture_packs_changed() {
    static u64 last_check = 0;
    const u64 now = armGetSystemTick();
    if (!changed.load() && armTicksToNs(now - last_check) < 100000000ull)
        return false;
    last_check = now;
    changed.store(false);
    std::lock_guard<std::mutex> lock(state_mutex);
    const std::string want_prompts = wanted_prompts();
    const bool want_hd = wanted_hd();
    if (want_prompts == shown_prompts && want_hd == shown_hd)
        return false;
    printf("[nx] texture packs: button prompts %s, HD textures %s\n",
        want_prompts.empty() ? "original" : want_prompts.c_str(), want_hd ? "on" : "off");
    shown_prompts = want_prompts;
    shown_hd = want_hd;
    return true;
}

// The packs, first ones winning: the button prompts, then the HD packs in name order.
std::vector<std::filesystem::path> nx_texture_pack_dirs() {
    std::vector<std::filesystem::path> dirs;
    std::lock_guard<std::mutex> lock(state_mutex);
    std::error_code ec;
    if (!shown_prompts.empty()) {
        const std::filesystem::path pack = std::filesystem::path(MP_DIR "/assets/button-prompts") / shown_prompts;
        if (is_pack(pack))
            dirs.push_back(pack);
        else
            printf("[nx] no button prompt pack at %s\n", pack.string().c_str());
    }
    if (shown_hd) {
        std::vector<std::filesystem::path> packs;
        for (const auto& entry : std::filesystem::directory_iterator(MP_DIR "/textures", ec))
            if (is_pack(entry.path()))
                packs.push_back(entry.path());
        std::sort(packs.begin(), packs.end());
        for (const auto& pack : packs) {
            printf("[nx] HD texture pack %s\n", pack.filename().string().c_str());
            dirs.push_back(pack);
        }
    }
    return dirs;
}

std::filesystem::path nx_texture_dump_dir() {
    const char* dump = getenv("DUMP_TEXTURES");
    if (dump == nullptr || strcmp(dump, "1") != 0)
        return {};
    const std::filesystem::path dir = MP_DIR "/dump";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    printf("[nx] dumping textures to %s\n", dir.string().c_str());
    return dir;
}

void nx_textures_add_options(recomp::config::Config& general, recomp::config::Config& graphics) {
    std::error_code ec;
    std::filesystem::create_directories(MP_DIR "/textures", ec);

    general.add_enum_option(
        prompts_option,
        "Button Prompts",
        "The buttons the game shows on screen. <recomp-color primary>Switch</recomp-color> shows the controller you "
        "play with: a Switch controller's buttons, a GameCube controller's on Nintendo's adapter, and the game's own "
        "N64 ones on the Nintendo Switch Online N64 controller. <recomp-color primary>Original</recomp-color> always "
        "shows the N64 controller's.",
        prompts_options,
        (uint32_t)Prompts::Switch);
    general.add_option_change_callback(prompts_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
            recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                prompts.store(as_enum(cur_value, (uint32_t)Prompts::Switch));
                changed.store(true);
            }
        });

    graphics.add_enum_option(
        hd_option,
        "HD Textures",
        "Loads the RT64 texture packs in the textures folder beside the game (sd:/switch/" NX_APP_ID "/textures), "
        "each a folder with its rt64.json or an .rtz file. <recomp-color primary>Docked Only</recomp-color> leaves "
        "them out in handheld mode, where the console has less memory and a slower GPU to spare.",
        hd_options,
        (uint32_t)HdTextures::DockedOnly);
    graphics.add_option_change_callback(hd_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
            recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                hd.store(as_enum(cur_value, (uint32_t)HdTextures::DockedOnly));
                changed.store(true);
            }
        });
}
