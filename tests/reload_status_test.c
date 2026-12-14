/*
 * After a plugin reload X-Plane sends no PLANE_LOADED message, so the
 * status_check timer runs main_intf() before bp_init() has found any
 * datarefs. This runs the real main_intf() path from that state. The dr_get
 * stubs assert on a zeroed dr_t, as libacfutils does.
 */
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef bool bool_t;
typedef struct { double x, y, z; } vect3_t;
typedef struct { const double *dr; } dr_t;
#define B_TRUE true
#define B_FALSE false
#define _(s) (s)
#define logMsg(...) ((void)0)

static struct {
    dr_t onground_any, local_vx, local_vy, local_vz, gear_deploy, mtow;
} drs;
static struct {
    struct {
        struct {
            int is_airliner, is_experimental, is_general_aviation, is_glider,
                is_helicopter, is_military, is_sci_fi, is_ultralight, is_vtol,
                fly_like_a_helo;
        } model_flags;
    } acf;
} bp;
static bool_t bp_started;

static double sim_onground, sim_speed, sim_gear, sim_mtow;
static int finds, shown, hidden;
static bool_t eligible, visible;

static void
fdr_find(dr_t *dr, const char *name)
{
    static const double zero = 0;

    finds++;
    if (strcmp(name, "sim/flightmodel/failures/onground_any") == 0)
        dr->dr = &sim_onground;
    else if (strcmp(name, "sim/flightmodel/position/local_vx") == 0)
        dr->dr = &sim_speed;
    else if (strcmp(name, "sim/aircraft/parts/acf_gear_deploy") == 0)
        dr->dr = &sim_gear;
    else if (strcmp(name, "sim/aircraft/weight/acf_m_max") == 0)
        dr->dr = &sim_mtow;
    else
        dr->dr = &zero;
}

static double dr_getf(const dr_t *dr)
{
    assert(dr->dr != NULL && "dataref \"\" has bad type 0");
    return (*dr->dr);
}
static int dr_geti(const dr_t *dr) { return ((int)dr_getf(dr)); }
static vect3_t VECT3(double x, double y, double z)
{
    vect3_t v = { x, y, z };
    return (v);
}
static double vect3_abs(vect3_t v)
{
    return (sqrt(v.x * v.x + v.y * v.y + v.z * v.z));
}

static void ground_ops_ui_set_aircraft_eligible(bool_t v) { eligible = v; }
static void ground_ops_ui_set_legacy_visibility(bool_t v) { visible = v; }
static void main_intf_update_automation(void) {}
static int bp_get_interface_mode(void) { return (1); }
static bool_t bp_interface_mode_uses_legacy_magic_squares(int m)
{
    return (m == 1);
}
static bool_t get_pref_widget_status(void) { return (B_FALSE); }
static void main_intf_show(void) { shown++; }
static void main_intf_hide(void) { hidden++; }

#include "reload_status.inc"

static void
reload(double onground, double speed, double gear, double mtow)
{
    memset(&drs, 0, sizeof(drs));
    finds = shown = hidden = 0;
    sim_onground = onground;
    sim_speed = speed;
    sim_gear = gear;
    sim_mtow = mtow;
}

int
main(void)
{
    /* Parked airliner */
    reload(1, 0, 1, 79000);
    main_intf(B_FALSE);
    assert(eligible && visible && shown == 1 && hidden == 0);

    /* The datarefs are looked up once, not on every timer tick */
    int first_finds = finds;
    main_intf(B_FALSE);
    assert(finds == first_finds && shown == 2);

    /* Parked light aircraft */
    reload(1, 0, 1, 1100);
    main_intf(B_FALSE);
    assert(!eligible && !visible && shown == 0 && hidden == 1);

    /* Airliner in flight, then taxiing */
    reload(0, 120, 0, 79000);
    main_intf(B_FALSE);
    assert(eligible && !visible && shown == 0 && hidden == 1);
    reload(1, 5, 1, 79000);
    main_intf(B_FALSE);
    assert(eligible && !visible && shown == 0 && hidden == 1);

    printf("Plugin reload status path passed.\n");
    return (0);
}
