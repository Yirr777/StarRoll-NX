#include "patches.h"
#include "overlays/ovl_67_LogosSequenceCopy/logos.h"

// Skip Intro (the Switch build's General tab; mp1_skip_intro, src/game/recomp_api.cpp, is 0 elsewhere): the game starts
// on its title. At boot the game calls scene 0x67 (gameman.c), whose first step below asks for the 64DD and goes on to
// 0x66, the logos (Nintendo 64, Nintendo, Hudson); once they end, 0x66 calls the opening story (0x61) and sets the
// scene history so that the story returns to the title (0x81, stat 0x91). With Skip Intro, 0x67 goes to the title
// itself, with the same stat; the 64DD check before it is the game's own (leo.c answers that none is attached).

s32 mp1_skip_intro(void);

RECOMP_PATCH void func_800F6AD4_LogosSequenceCopy(void) {
    s32 var_s0;

    var_s0 = 1;
    omInitObjMan(0xA, 0xA);
    LeoDriveExistBool = func_800827C0() == 1;
    if (LeoDriveExistBool != 0) {
        D_800F6F70_LogosSequenceCopy = LeoDriveExist(0x95, 0x96, &D_800ECDE8, 8);
        if (D_800F6F70_LogosSequenceCopy != 0) {
            LeoDriveExistBool = 0;
        } else if (osGetMemSize() < 0x800000) {
            omAddPrcObj(func_800F6778_LogosSequenceCopy, 0x5000, 0, 0);
            D_800F6F70_LogosSequenceCopy = 0x2C;
            var_s0 = 0;
        }
    }
    if (var_s0 != 0) {
        // @recomp Straight to the title with Skip Intro.
        omOvlGotoEx(mp1_skip_intro() ? 0x81 : 0x66, 0, 0x91);
    }
}
