// Dialog Skip for MHGURecomp: talking to a quest counter NPC goes straight to the Quest Counter.
// Priority talks (yellow / red speech box) and talks with a choice still play.
// A Forge plugin for Monster Hunter Generations Ultimate 1.4.0. The offsets below are for that version only.
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;

// ---- Forge plugin API
typedef struct { u32 target, detour, original, ctx, ctxcell; u8 has_ctx, pad[3]; } Hook;
extern Hook forge_hook_create(void *target, void *detour, void **original);
extern u32 forge_mem_getMainTextAddr(void);
extern void forge_log(int level, const char *fmt, ...);   // level: 1 info, 2 error
#define EXPORT __attribute__((visibility("default")))

#define U8(p, o)  (*(volatile u8 *)((p) + (o)))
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
#define FAC_COUNTER   0
#define ST_SCRIPT     3        // a script starts
#define ST_END_TALK   10       // closes the window, then the game opens the facility itself
static void *g_orig_talk;

// The script of the category just picked: slot = s16 [npc + 0x17EA + 2 * category], first entry = u16 [npc + 0x170C +
// 4 * slot]; entries through OFF_SCRIPT_ENTRY(npc + 0x16EC, index), type u8 at +8. Types 3 / 4 are a choice; types 2, 7,
// 8, 10, 14, 15 (mask 0x3161 from 2) end the script. Returns 1 if there is a choice (e.g. Cancel Quest) or it can't tell.
#define OFF_SCRIPT_ENTRY 0x2481CCu
typedef u32 (*fn_ent)(u32, u32);
static int script_choice(u32 npc, u32 cat, char *types, int max) {
    int n = 0, choice = 0;
    if (cat > 0x40) return 1;
    short slot = *(volatile short *)(npc + 0x17EA + 2 * cat);
    if (slot < 0 || slot > 0x40) return 1;
    u32 base = U16(npc, 0x170C + 4 * (u32)slot);
    for (u32 i = 0; i < 48; i++) {
        u32 e = ((fn_ent)(T + OFF_SCRIPT_ENTRY))(npc + 0x16EC, base + i);
        if (!e || !ok(e, 12)) break;
        u32 t = U8(e, 8);
        if (n < max - 3) { types[n++] = "0123456789ABCDEF"[(t >> 4) & 15]; types[n++] = "0123456789ABCDEF"[t & 15]; types[n++] = ' '; }
        if (t == 3 || t == 4) choice = 1;
        if (t >= 2 && t <= 15 && ((0x3161u >> (t - 2)) & 1)) break;
    }
    types[n] = 0;
    return choice;
}
static u16 g_counter_ids[8] = {2};   // NPCs seen opening the Quest Counter (Bherna Gal = 2 from the start)
static int counter_id(u32 id) { for (int i = 0; i < 8; i++) if (g_counter_ids[i] == id) return 1; return 0; }
static void counter_add(u32 id) { for (int i = 0; i < 8; i++) { if (g_counter_ids[i] == id) return; if (!g_counter_ids[i]) { g_counter_ids[i] = (u16)id; return; } } }
static u32 g_logged;
static u32 talk_hook(u32 npc, u32 a1, u32 a2, u32 a3) {
    u8 s0 = npc ? U8(npc, NPC_STATE) : 0;
    u32 r = ((fn_upd)g_orig_talk)(npc, a1, a2, a3);
    if (!npc || U8(npc, NPC_STATE) != ST_SCRIPT || s0 == ST_SCRIPT) return r;
    u32 cat = U16(npc, NPC_CATEGORY), fac = U16(npc, NPC_FACILITY), id = U16(npc, NPC_ID);
    if (fac == FAC_COUNTER) counter_add(id);
    if (!counter_id(id)) return r;
    char types[64];
    int choice = script_choice(npc, cat, types, sizeof types);
    const char *what;
    if (cat >= 2 && cat <= 0xB) what = "priority talk: plays";
    else if (choice) what = "has a choice: plays";
    else { U8(npc, NPC_STATE) = ST_END_TALK; what = fac == FAC_COUNTER ? "skipped -> Quest Counter" : "skipped"; }
    if (g_logged < 300) {
        g_logged++;
        forge_log(1, "[dialogskip] npc %X talk category %X, facility %X, entries %s: %s", id, cat, fac, types, what);
    }
    return r;
}

EXPORT void forge_onLoad(u8 *param) {
    ((u16 *)param)[0] = 1; ((u16 *)param)[1] = 0; ((u16 *)param)[2] = 0;   // version
    const char *nm = "Dialog Skip";
    int i = 0; for (; nm[i]; i++) param[6 + i] = nm[i]; param[6 + i] = 0;
}
EXPORT void forge_onInit(void) {
    T = forge_mem_getMainTextAddr();
    Hook k = forge_hook_create((void *)(T + OFF_TALK), (void *)talk_hook, &g_orig_talk);
    if (k.original) forge_log(1, "[dialogskip] v1.0 loaded");
    else forge_log(2, "[dialogskip] hook failed");
}
