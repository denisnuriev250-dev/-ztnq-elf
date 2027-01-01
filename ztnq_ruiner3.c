/* ==========================================================================
 * ztnq_ruiner3.c — extension du mod menu ZTNQ
 * Cible : GTA V Online (PS5, jailbreak) — payload .elf
 * ========================================================================== */

#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>

#if __has_include(<ps5/pad.h>)
  #include <ps5/pad.h>
#else
  typedef struct { uint32_t buttons; } ScePadData;
  extern int scePadOpen (int, int, int, void *);
  extern int scePadReadState (int, ScePadData *);
#endif

/* ------------------------------------------------------------------ PORT */
extern void  ztnq_draw_panel (const char *title, const char *sub,
                              float x, float y, float w, float h)
                              __attribute__((weak));
extern void  ztnq_draw_row   (const char *label, bool selected, bool disabled)
                              __attribute__((weak));
extern void  ztnq_notify     (const char *msg) __attribute__((weak));
extern float ztnq_screen_w   (void) __attribute__((weak));
extern uint64_t ztnq_native  (uint64_t hash, uint64_t *args, int argc)
                              __attribute__((weak));
extern uint32_t ztnq_pad_read (void) __attribute__((weak));

/* ------------------------------------------------------------- NATIVES */
#define N_CREATE_VEHICLE        0xAF35D0D2583051B0ULL
#define N_DELETE_VEHICLE        0xEA386986E786A54FULL
#define N_SET_AS_NO_LONGER      0x629BFA74418D6239ULL
#define N_SET_MISSION_ENTITY    0xAD738C3085FE7E11ULL
#define N_ON_GROUND_PROPERLY    0x49733E92263139D1ULL
#define N_STRONG_AXLES          0x252E5F915B0CFF6BULL
#define N_ENGINE_ON             0x2497C4717C8B881EULL
#define N_DIRT_LEVEL            0x79D2C6A4D2A4E4B6ULL
#define N_FIXED                 0x115722B1B9C34C90ULL
#define N_PED_INTO_VEHICLE      0xF75B0D629E1C063DULL
#define N_VEHICLE_PED_USING     0x6094AD011A2EA87DULL
#define N_ENTITY_COORDS         0x3FEF770D40960D5AULL
#define N_ENTITY_HEADING        0xE83D4F9BA2A38914ULL
#define N_REQUEST_MODEL         0x963D27A58DF860ACULL
#define N_HAS_MODEL_LOADED      0x98A4EB5D89A0C952ULL
#define N_MODEL_NO_LONGER       0xE532F5D78798DAABULL
#define N_OWNED_BY_PLAYER       0x4C241E39B23DF959ULL
#define N_PLAYER_ID             0x4F8644AF03D0E0D6ULL
#define N_PLAYER_PED            0x43A66C31C68491C0ULL
#define N_GAME_TIMER            0x9CD27B0045628463ULL

#define H_ADDER   0x84B0A2B0u
#define H_RUINER3 0x2E5AFD37u

/* --------------------------------------------------------------- HELPERS */
static uint64_t fbits (float f) { uint32_t u; memcpy (&u, &f, 4); return (uint64_t)u; }

static uint64_t nat (uint64_t h, int argc, ...)
{
    if (!ztnq_native) return 0;
    uint64_t a[12] = {0};
    va_list ap; va_start (ap, argc);
    for (int i = 0; i < argc && i < 12; i++) a[i] = va_arg (ap, uint64_t);
    va_end (ap);
    return ztnq_native (h, a, argc);
}

static void msg (const char *s) { if (ztnq_notify) ztnq_notify (s); }
static uint64_t me_ped (void) { return nat (N_PLAYER_PED, 1, nat (N_PLAYER_ID, 0)); }
static uint64_t my_vehicle (void) { return nat (N_VEHICLE_PED_USING, 1, me_ped()); }

/* ------------------------------------------------------------- ÉTAT MENU */
enum { ROW_SPAWN_ADDER, ROW_CHANGE_RUINER3, ROW_STORE, ROW_FIX, ROW_COUNT };

static bool     g_open      = false;
static int      g_sel       = 0;
static uint32_t g_lastPad   = 0;
static uint32_t g_holdSince = 0;

/* --------------------------------------------------------------- ACTIONS */
static bool request_model (uint32_t model)
{
    nat (N_REQUEST_MODEL, 1, (uint64_t)model);
    uint32_t t0 = (uint32_t)nat (N_GAME_TIMER, 0);
    while (!nat (N_HAS_MODEL_LOADED, 1, (uint64_t)model)) {
        if ((uint32_t)nat (N_GAME_TIMER, 0) - t0 > 3000) return false;
    }
    return true;
}

static void row_spawn_adder (void)
{
    if (!request_model (H_ADDER)) { msg ("Adder : chargement echoue"); return; }

    uint64_t ped = me_ped();
    uint64_t ptr = nat (N_ENTITY_COORDS, 2, ped, 1);
    if (!ptr) { msg ("Coordonnees introuvables"); return; }
    float *c = (float *)ptr;

    uint64_t hh = nat (N_ENTITY_HEADING, 1, ped);
    float hdg = ((float *)&hh)[0];

    uint64_t veh = nat (N_CREATE_VEHICLE, 7, (uint64_t)H_ADDER,
                        fbits (c[0]), fbits (c[1]), fbits (c[2]),
                        fbits (hdg), 1, 1);
    if (!veh) { msg ("Spawn Adder echoue"); return; }

    nat (N_ON_GROUND_PROPERLY, 2, veh, fbits (5.0f));
    nat (N_ENGINE_ON, 4, veh, 1, 1, 0);
    nat (N_PED_INTO_VEHICLE, 3, ped, veh, (uint64_t)-1);
    nat (N_OWNED_BY_PLAYER, 2, veh, 1);
    nat (N_MODEL_NO_LONGER, 1, (uint64_t)H_ADDER);

    msg ("Adder spawn - passe a Change Model");
}

static void row_change_ruiner3 (void)
{
    uint64_t ped = me_ped();
    uint64_t old = my_vehicle();
    if (!old) { msg ("Monte dans l'Adder d'abord"); return; }
    if (!request_model (H_RUINER3)) { msg ("ruiner3 : chargement echoue"); return; }

    uint64_t ptr = nat (N_ENTITY_COORDS, 2, old, 1);
    if (!ptr) { msg ("Coordonnees introuvables"); return; }
    float *c = (float *)ptr;

    uint64_t hh = nat (N_ENTITY_HEADING, 1, old);
    float hdg = ((float *)&hh)[0];

    uint64_t veh = nat (N_CREATE_VEHICLE, 7, (uint64_t)H_RUINER3,
                        fbits (c[0]), fbits (c[1]), fbits (c[2]),
                        fbits (hdg), 1, 1);
    if (!veh) { msg ("Creation ruiner3 echouee"); return; }

    nat (N_SET_MISSION_ENTITY, 3, veh, 1, 1);
    nat (N_ON_GROUND_PROPERLY, 2, veh, fbits (5.0f));
    nat (N_STRONG_AXLES, 2, veh, 1);
    nat (N_ENGINE_ON, 4, veh, 1, 1, 0);
    nat (N_DIRT_LEVEL, 2, veh, 0);
    nat (N_FIXED, 1, veh);
    nat (N_PED_INTO_VEHICLE, 3, ped, veh, (uint64_t)-1);

    nat (N_OWNED_BY_PLAYER, 2, veh, 1);
    nat (N_SET_MISSION_ENTITY, 3, veh, 0, 0);

    nat (N_SET_AS_NO_LONGER, 1, (uint64_t)&old);
    nat (N_DELETE_VEHICLE, 1, (uint64_t)&old);
    nat (N_MODEL_NO_LONGER, 1, (uint64_t)H_RUINER3);

    msg ("Modele -> ruiner3. Va au garage, ne sors pas.");
}

static void row_store (void)
{
    uint64_t veh = my_vehicle();
    if (!veh) { msg ("Aucun vehicule"); return; }

    nat (N_OWNED_BY_PLAYER, 2, veh, 1);
    nat (N_SET_MISSION_ENTITY, 3, veh, 0, 0);
    nat (N_DIRT_LEVEL, 2, veh, 0);
    nat (N_ON_GROUND_PROPERLY, 2, veh, fbits (5.0f));
    msg ("Vehicule marque personnel - entre au garage");
}

static void row_fix (void)
{
    uint64_t veh = my_vehicle();
    if (!veh) { msg ("Aucun vehicule"); return; }
    nat (N_FIXED, 1, veh);
    nat (N_DIRT_LEVEL, 2, veh, 0);
    msg ("Vehicule repare");
}

/* ---------------------------------------------------------------- INPUT */
#define PAD_UP     0x0010
#define PAD_DOWN   0x0040
#define PAD_CROSS  0x4000
#define PAD_CIRCLE 0x2000
#define PAD_L1     0x0400

static void on_pad (uint32_t pad)
{
    bool pressed = (pad & ~g_lastPad) != 0;

    if ((pad & PAD_L1) && (pad & PAD_CIRCLE)) {
        uint32_t now = (uint32_t)nat (N_GAME_TIMER, 0);
        if (g_holdSince == 0) g_holdSince = now;
        else if (now - g_holdSince > 60) {
            g_open = !g_open;
            g_sel = 0;
            g_holdSince = 0;
        }
    } else g_holdSince = 0;

    if (g_open && pressed) {
        if (pad & PAD_UP)   g_sel = (g_sel + ROW_COUNT - 1) % ROW_COUNT;
        if (pad & PAD_DOWN) g_sel = (g_sel + 1) % ROW_COUNT;
        if (pad & PAD_CIRCLE) g_open = false;
        if (pad & PAD_CROSS) {
            switch (g_sel) {
                case ROW_SPAWN_ADDER:    row_spawn_adder();    break;
                case ROW_CHANGE_RUINER3: row_change_ruiner3(); break;
                case ROW_STORE:          row_store();          break;
                case ROW_FIX:            row_fix();            break;
            }
        }
    }
    g_lastPad = pad;
}

/* ------------------------------------------------------------------ DRAW */
static void draw (void)
{
    if (!g_open || !ztnq_draw_panel || !ztnq_draw_row || !ztnq_screen_w) return;

    const float w = 300.0f, h = 246.0f, m = 24.0f;
    const float x = ztnq_screen_w() - w - m;
    const float y = 130.0f;

    ztnq_draw_panel ("ztnq", "RUINER3 UNLOCK", x, y, w, h);

    const char *labels[ROW_COUNT] = {
        "Spawn Vehicle : Adder",
        "Change Model : ruiner3",
        "Store Vehicle to Garage",
        "Repair Vehicle"
    };
    for (int i = 0; i < ROW_COUNT; i++)
        ztnq_draw_row (labels[i], i == g_sel, false);

    ztnq_draw_row ("L1+Circle : fermer", false, true);
}

/* ----------------------------------------------------------------- ENTRY */
void ztnq_ext_tick (uint32_t pad)
{
    on_pad (pad);
    draw();
}

int main (void)
{
    int handle = -1;
    if (!ztnq_pad_read)
        handle = scePadOpen (0, 0, 0, NULL);

    for (;;) {
        uint32_t pad = 0;

        if (ztnq_pad_read)            pad = ztnq_pad_read ();
        else if (handle >= 0) {
            ScePadData d;
            if (scePadReadState (handle, &d) == 0) pad = d.buttons;
        }

        ztnq_ext_tick (pad);
        usleep (16000);
    }
    return 0;
}
