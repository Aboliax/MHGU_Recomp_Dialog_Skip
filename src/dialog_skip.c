// Dialog Skip for MHGURecomp, fast-forward version.
// 1. NPCs that open a menu (quest counters, shops, ...): small talk is skipped and the menu opens at once. Priority talks
//    (yellow / red speech box) and talks that do more than show text (choices, ...) still play.
// 2. Any talk that plays: hold the confirm button to run through its text. It stops at a choice.
// A Forge plugin for Monster Hunter Generations Ultimate 1.4.0. The offsets below are for that version only.
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;

// ---- Forge plugin API
typedef struct { u32 target, detour, original, ctx, ctxcell; u8 has_ctx, pad[3]; } Hook;
extern Hook forge_hook_create(void *target, void *detour, void **original);
extern u32 forge_mem_getMainTextAddr(void);
extern void forge_log(int level, const char *fmt, ...);   // level: 1 info, 2 error
#define EXPORT __attribute__((visibility("default")))

#define U8(p, o)  (*(volatile u8 *)((p) + (o)))
#define U32(p, o) (*(volatile u32 *)((p) + (o)))
#define U16(p, o) (*(volatile u16 *)((p) + (o)))
typedef u32 (*fn_upd)(u32, u32, u32, u32);
static u32 T;   // where the game's code starts

// Is [a, a + n) inside the game's heap or its main image?
#define MAIN_END 0x02347000u
#define HEAP_LO  0x08000000u
#define HEAP_HI  0xA8000000u
static int ok(u32 a, u32 n) {
    if (a >= HEAP_LO && a < HEAP_HI && n <= HEAP_HI - a) return 1;
    return a >= 0x00200000u && a < MAIN_END && n <= MAIN_END - a;
}

// ---- The NPC talk update (r0 = the NPC, runs while talking).
#define OFF_TALK      0x6CE4B8u
#define NPC_ID        0x16C0   // u16
#define NPC_STATE     0x16C2   // u8, the talk's state
#define NPC_FACILITY  0x16C4   // u16, opened after the talk: 0 = Quest Counter, 0x17 = none
#define NPC_CATEGORY  0x16E8   // u16, picked when the state turns 3: 2..0xB priority talk, 0xC chatter, 0x12 farewell
#define NPC_ENTRY     0x1850   // u16, first entry of the running script
#define OPENS_MENU(f) ((f) <= 0x16 && (f) != 0xC)   // the values the game opens something for; 0xC and 0x17 just end the talk
#define CAT_FAREWELL  0x12
#define ST_SCRIPT     3        // a script starts
#define ST_DONE       6        // the script has ended: the game marks it as read, picks the next one or opens the facility
static void *g_orig_talk;

// The script of the category just picked: slot = s16 [npc + 0x17EA + 2 * category], first entry = u16 [npc + 0x170C +
// 4 * slot]; entries through OFF_SCRIPT_ENTRY(npc + 0x16EC, index), type u8 at +8. Type 1 is a line of text, type 2 the
// last line; every other type does more (3, 4, 14, 15 ask for a choice). u16 at +0x20 is what the entry does when the
// script ends: 3 = no menu this time (the Palico armory before the first Palico is hired says so). u16 at +0x24: 1 = it
// gives the player something.
// Returns 1 if the script is nothing but text on the way to a menu, with the index of its first entry in *first.
#define OFF_SCRIPT_ENTRY 0x2481CCu
typedef u32 (*fn_ent)(u32, u32);
static int plain_text(u32 npc, u32 cat, u32 *first) {
    if (cat > 0x40) return 0;
    short slot = *(volatile short *)(npc + 0x17EA + 2 * cat);
    if (slot < 0 || slot > 0x40) return 0;
    u32 base = *first = U16(npc, 0x170C + 4 * (u32)slot);
    for (u32 i = 0; i < 64; i++) {
        u32 e = ((fn_ent)(T + OFF_SCRIPT_ENTRY))(npc + 0x16EC, base + i);
        if (!e || !ok(e, 0x2A)) return 0;
        if (U16(e, 0x20) == 3 || U16(e, 0x24) == 1) return 0;
        u32 t = U8(e, 8);
        if (t == 2) return 1;
        if (t != 1) return 0;
    }
    return 0;
}
static u16 g_menu_ids[64]; static u32 g_menu_n;   // NPCs seen opening a menu: their goodbye is skipped too
static int menu_id(u32 id) { for (u32 i = 0; i < g_menu_n; i++) if (g_menu_ids[i] == id) return 1; return 0; }
static u32 g_logged;
static u32 talk_hook(u32 npc, u32 a1, u32 a2, u32 a3) {
    u8 s0 = npc ? U8(npc, NPC_STATE) : 0;
    u32 r = ((fn_upd)g_orig_talk)(npc, a1, a2, a3);
    if (!npc || U8(npc, NPC_STATE) != ST_SCRIPT || s0 == ST_SCRIPT) return r;
    u32 cat = U16(npc, NPC_CATEGORY), fac = U16(npc, NPC_FACILITY), id = U16(npc, NPC_ID);
    if (OPENS_MENU(fac) && !menu_id(id) && g_menu_n < 64) g_menu_ids[g_menu_n++] = (u16)id;
    // After the menu closes there is no facility any more, only lines like the goodbye or "quest accepted" (0x10, 0x12..0x18).
    int after = !OPENS_MENU(fac) && menu_id(id) && (cat == 0x10 || (cat >= CAT_FAREWELL && cat <= 0x18));
    u32 first = 0;
    const char *what;
    if (cat >= 2 && cat <= 0xB) what = "priority talk: plays";
    else if (!OPENS_MENU(fac) && !after) what = "no menu: plays";
    else if (!plain_text(npc, cat, &first)) what = "more than text: plays";
    else { U16(npc, NPC_ENTRY) = (u16)first; U8(npc, NPC_STATE) = ST_DONE; what = "skipped"; }
    if (g_logged < 300) {
        g_logged++;
        forge_log(1, "[dialogskip] npc %X talk category %X, facility %X: %s", id, cat, fac, what);
    }
    return r;
}

// ---- Fast-forward: cUIOTalkWindow's update (vf19), the text window of every talk.
// It reads the menu buttons' new presses; with the confirm button held it gets a new press every update, so a line that
// is being typed is finished, a full page turns and the last page closes, exactly as if the button were hammered.
#define OFF_TALK_WINDOW 0x63CEF4u
#define WIN_LAYOUT      0x24   // -> layout, for OFF_TEXT_STATE
#define WIN_MODE        0x4C   // 1 = text, 3 / 4 = text that ends in a choice
#define OFF_TEXT_STATE  0x547800u   // (layout, 4) -> 1 typing, 4 page full, 0 / 3 all shown
#define OFF_TEXT_FINISH 0x547878u   // (layout, 4): show the rest of the page at once
#define OFF_MENU_SOUND  0x54F260u   // (kind, sound)
#define GOT_SPAD        0x183931Cu  // -> &sPad
#define SPAD_MENU_HELD  0x6BF4      // u32, menu buttons held
#define SPAD_MENU_TRIG  0x6BFC      // u32, menu buttons pressed this update
#define BTN_CONFIRM     0x2000u
#define G_SYSTEM        0x2126764u  // -> sMain, +0x68 float: 60 fps frames per update
#define HOLD_FRAMES     18.0f       // 0.3 s: a normal press must not start it
static void *g_orig_window, *g_orig_sound;
static float g_held;
static int g_mute;
static u32 sound_hook(u32 a, u32 b, u32 c, u32 d) { return g_mute ? 0 : ((fn_upd)g_orig_sound)(a, b, c, d); }
static u32 window_hook(u32 win, u32 a1, u32 a2, u32 a3) {
    u32 got = U32(T, GOT_SPAD), pad = ok(got, 4) ? U32(got, 0) : 0;
    if (!win || !ok(pad, SPAD_MENU_TRIG + 4)) return ((fn_upd)g_orig_window)(win, a1, a2, a3);
    if (!(U32(pad, SPAD_MENU_HELD) & BTN_CONFIRM)) g_held = 0;
    else if (g_held < HOLD_FRAMES) {
        u32 sys = U32(T, G_SYSTEM);
        float s = ok(sys, 0x6C) ? *(volatile float *)(sys + 0x68) : 1.0f;
        g_held += s > 0.05f && s < 8.0f ? s : 1.0f;
    }
    u32 mode = U32(win, WIN_MODE), lay = U32(win, WIN_LAYOUT);
    int press = 0;
    if (g_held >= HOLD_FRAMES && lay) {
        if (mode == 1) press = 1;
        else if (mode == 3 || mode == 4) {   // never press on the choice itself: only finish and turn full pages
            u32 t = ((fn_ent)(T + OFF_TEXT_STATE))(lay, 4);
            if (t == 1) ((fn_ent)(T + OFF_TEXT_FINISH))(lay, 4);
            press = t == 4;
        }
    }
    if (!press) return ((fn_upd)g_orig_window)(win, a1, a2, a3);
    u32 trig = U32(pad, SPAD_MENU_TRIG);
    U32(pad, SPAD_MENU_TRIG) = trig | BTN_CONFIRM;
    g_mute = 1;   // no page sound on every update
    u32 r = ((fn_upd)g_orig_window)(win, a1, a2, a3);
    g_mute = 0;
    U32(pad, SPAD_MENU_TRIG) = trig;
    return r;
}

EXPORT void forge_onLoad(u8 *param) {
    ((u16 *)param)[0] = 1; ((u16 *)param)[1] = 1; ((u16 *)param)[2] = 0;   // version
    const char *nm = "Dialog Skip";
    int i = 0; for (; nm[i]; i++) param[6 + i] = nm[i]; param[6 + i] = 0;
}
EXPORT void forge_onInit(void) {
    T = forge_mem_getMainTextAddr();
    Hook k = forge_hook_create((void *)(T + OFF_TALK), (void *)talk_hook, &g_orig_talk);
    Hook w = forge_hook_create((void *)(T + OFF_TALK_WINDOW), (void *)window_hook, &g_orig_window);
    Hook m = forge_hook_create((void *)(T + OFF_MENU_SOUND), (void *)sound_hook, &g_orig_sound);
    if (k.original && w.original && m.original) forge_log(1, "[dialogskip] v1.1 fast-forward loaded");
    else forge_log(2, "[dialogskip] a hook failed");
}
