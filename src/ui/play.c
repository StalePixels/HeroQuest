/* A quest: the turns of the heroes, with the pointer, the icons and the map. */
#include "../game.h"
#include "far.h"

/* Is the pointer in one of the places of a list of the original? Its number, or 0xFF. */
static uint8_t place_of(const uint8_t *p)
{
    uint8_t x = pointer_cell_x(), y = pointer_cell_y(), n;

    for (n = 0; *p < 0xFE; ++n, p += 6)
        if (x >= p[0] && x < p[1] && y >= p[2] && y < p[3])
            return n;
    return 0xFF;
}

/* Has fire been pressed? It waits until it is up again. */
static uint8_t pressed(void)
{
    if (!(keys & KEY_FIRE))
        return 0;
    fire_wait_off();
    return 1;
}

static void pointer_frame(void)
{
    pointer_move();
    frame();
}

/* A question: the places of its two answers are at arg[0], arg[1]. */
void *ui_box_yes(void)
{
    const uint8_t *icons = ORIG(arg[0] | (uint16_t)arg[1] << 8);
    uint8_t n;

    waits = WAITS_YES;
    for (;;) {
        pointer_frame();
        if (!pressed())
            continue;
        n = place_of(icons);
        if (n != 0xFF)
            break;
    }
    waits = WAITS_NOT;
    /* the routine of the place says which: 0x7450 is no, 0x7457 yes */
    return (void *)(uint16_t)(icons[6 * n + 4] == 0x57);
}

/* --- the map ------------------------------------------------------------------ */

#define POINTS_NOTHING 0
#define POINTS_FOE     1
#define POINTS_HERO    2
#define POINTS_DARK    3

static uint8_t points, points_hero;
static uint16_t points_cell;
static uint16_t name_shown;

/* The name of what is under the pointer, and what it is. */
static void map_look(void)
{
    uint8_t x, y, t, i;
    const uint8_t *name = 0;
    uint16_t c;

    points = POINTS_NOTHING;
    if (point_y >= 12 && point_y < 12 + 8 * ROWS && point_x >= 36 && point_x < 36 + 8 * COLUMNS) {
        x = (uint8_t)(point_x - 36) >> 3;
        y = (uint8_t)(point_y - 12) >> 3;
        c = points_cell = CELL(x, y);
        t = board->things[c];
        if (!(board->rooms[c] & SEEN))
            points = POINTS_DARK;
        else if (t && t < T_ROCK) {
            points = POINTS_FOE;
            foe = monsters + t - 1;
            name = ORIG(ORIG16(0xB5B8 + 2 * foe->picture));
        } else if (t >= T_STAIRS || (t && t < T_PIT))
            name = ORIG(0xB687) + 10 * ORIG(0xB658)[t - T_ROCK];
        else
            for (i = 0; i != HEROES; ++i)
                if (heroes[i].alive && heroes[i].x == x && heroes[i].y == y) {
                    points = POINTS_HERO;
                    points_hero = i;
                    name = lore + LORE_NAMES + 10 * i;
                    break;
                }
    }
    if ((uint16_t)name == name_shown)
        return;
    name_shown = (uint16_t)name;
    text(0xB684);
    if (name) {
        text(0xB5D2);
        text_run(name);
    }
}

static void map_begin(void)
{
    FAR(plan_draw, BANK_VIEW);
    sprites[0].shows = 1;
    name_shown = 1;
    screen_show();
}

/* The hero looks at the map until fire. */
static void map_show(void)
{
    ask_sound(6);
    map_begin();
    waits = WAITS_MAP;
    do {
        pointer_frame();
        map_look();
    } while (!pressed());
    waits = WAITS_NOT;
}

/* --- the page of things ----------------------------------------------------------- */

/* The names of what is there, one under the other. What is in use is dark on light. */
static void names(uint16_t place, uint16_t list, uint8_t bits, uint8_t used, uint8_t n)
{
    const uint8_t *l = script_of(list);

    text_at(place);
    for (; n; --n, l += 2, bits >>= 1, used >>= 1)
        if (bits & 1) {
            const uint8_t *p = script_of(l[0] | (uint16_t)l[1] << 8);
            uint16_t at = text_place;

            if (used & 1)
                text_turned(p);
            else
                text_run(p);
            text_at(at + 256);
        }
}

static void group_draw(uint8_t n)
{
    uint16_t spell;

    switch (n) {
    case 0:
        text(0xB816);
        names(0x0101, 0x9761, hero->items, hero->items_on, 7);
        break;
    case 1:
        text(0xB828);
        names(0x010F, 0x97A8, hero->finds, hero->finds_on, 5);
        break;
    case 2:
        text(0xB841);
        names(0x0A01, 0x97F7, hero->weapons, hero->weapon_on, 8);
        break;
    case 3:
    case 5:
        text(n == 3 ? 0xB853 : 0xB875);
        spell = hero->spell ? (uint16_t)1 << (hero->spell - 1) : 0;
        names(0x080F, 0x986E, hero->spells, (uint8_t)spell & 63, 6);
        names(text_place, 0x98B7, hero->spells2, (uint8_t)(spell >> 6), 6);
        break;
    case 4:
        text(0xB864);
        names(0x0D0F, 0x9846, hero->armour & 15, hero->armour_on, 4);
        break;
    case 6:
        text(0xB886);
        names(0x0A01, 0x97F7, hero->weapons, hero->weapon_on, 1);
        break;
    default:
        text(0xB8B2);
        if (hero->armour & A_TOOLKIT)
            text(0xB897);
    }
}

static void things_draw(void)
{
    uint8_t shows = lore[LORE_WAYS + me], i;

    screen_draw_hidden();
    screen_clear();
    text(0xB8A8);
    if (hero->armour & A_MAGNUS)
        text(0xB8B3);
    if (hero->armour & A_HOARD)
        text(0xB8C4);
    for (i = 0; i != 8; ++i)
        if (shows & (1 << i))
            group_draw(i);
    screen_show();
}

/* What the hero has, and what is in use. `spells`: they can be taken too. */
static void things_page(uint8_t spells)
{
    uint8_t mask = lore[LORE_MASKS + (spells ? 0 : 4) + me], i, x, y, done = 0;
    const uint8_t *p;

    FAR(figures_hide, BANK_VIEW);
    sprites[0].shows = 1;
    things_draw();
    waits = WAITS_THINGS;
    do {
        pointer_frame();
        if (!pressed())
            continue;
        x = pointer_cell_x();
        y = pointer_cell_y();
        for (i = 0, p = lore + LORE_PAGE; i != 10; ++i, p += 6) {
            if ((i < 8 && !(mask & (1 << i))) || x < p[0] || x >= p[1] || y < p[2] || y >= p[3])
                continue;
            if (i == 8)
                return;
            arg[0] = i == 9 ? GROUP_DROP : place_groups[i];
            arg[1] = y - p[2];
            done = thing_use();
            if (!done)
                things_draw();
            break;
        }
    } while (!done && !over);
    waits = WAITS_NOT;
}

/* --- attack and magic -------------------------------------------------------------------- */

static void attack_turn(void)
{
    uint8_t x, y;

    if (!attack_begin())
        return;
    for (;;) {
        map_begin();
        text(0xB8D3);
        waits = WAITS_MAP;
        for (;;) {
            pointer_frame();
            map_look();
            if (!pressed())
                continue;
            x = pointer_cell_x();
            y = pointer_cell_y();
            if (y == 21) {
                if (x >= 14 && x < 20) {
                    things_page(0);
                    if (over)
                        return;
                    map_begin();
                    text(0xB8D3);
                    waits = WAITS_MAP;
                } else if (x >= 23 && x < 29) {
                    attack_undo();
                    waits = WAITS_NOT;
                    return;
                }
            } else if (points == POINTS_FOE)
                break;
        }
        waits = WAITS_NOT;
        sprites[0].shows = 0;
        if (!attack())
            return;
    }
}

static void magic_turn(void)
{
    uint8_t what;

    if (me == RAGNAR)
        return;
    ask_sound(6);
    things_page(1);
    if (over || !hero->spell)
        return;
    what = spell_targets();
    map_begin();
    waits = WAITS_MAP;
    for (;;) {
        pointer_frame();
        map_look();
        if (!pressed())
            continue;
        arg[1] = (uint8_t)points_cell;
        arg[2] = (uint8_t)(points_cell >> 8);
        if (points == POINTS_HERO && what & TARGET_HERO)
            arg[0] = points_hero;
        else if (points == POINTS_FOE && what & TARGET_MONSTER)
            arg[0] = 5;
        else if (points == POINTS_DARK && what & TARGET_CELL)
            arg[0] = 6;
        else
            continue;
        break;
    }
    waits = WAITS_NOT;
    sprites[0].shows = 0;
    cast_at();
}

/* --- a turn ----------------------------------------------------------------------------------- */

static void dice_roll(void)
{
    uint8_t n = 0;

    waits = WAITS_DICE;
    fire_wait_off();
    do {
        ++n;
        arg[0] = !(n & 4);
        FAR(room_blink, BANK_VIEW);
        turn_dice();
        ask_sound(5);
        frames(PASS_FRAMES);
        keys_read();
    } while (!(keys & KEY_FIRE));
    waits = WAITS_NOT;
    arg[0] = 1;
    FAR(room_blink, BANK_VIEW);
    fire_wait_off();
    frames(10);
}

static void after_step(uint8_t r, uint8_t way)
{
    if (r == STEP_WALK) {
        arg[0] = way;
        FAR(room_walk, BANK_VIEW);
    } else if (r == STEP_ROOM)
        ask_sound(0);
}

/* Fire on the floor: the nearest cell of the view, the last of equal ones. */
static void floor_click(void)
{
    const uint8_t *p = ORIG(0xC40C);
    uint8_t i, best = 0xFF, at = 0, dx, dy;
    int16_t cell;

    for (i = 0; i != 52; ++i, p += 2) {
        dx = (uint8_t)(p[1] + 0x24);
        dx = dx > (uint8_t)point_x ? dx - (uint8_t)point_x : (uint8_t)point_x - dx;
        dy = (uint8_t)(p[0] + 12);
        dy = dy > (uint8_t)point_y ? dy - (uint8_t)point_y : (uint8_t)point_y - dy;
        dy = (uint8_t)((dx >> 1) + dy) >> 1;
        if (dy <= best) {
            best = dy;
            at = i;
        }
    }
    cell = view_at;
    if (at < 45)
        cell += ORIG(0xB737)[at];
    else
        cell += (int16_t)ORIG16(0xB764 + 2 * (at - 45));
    if (cell < 0)
        return;
    arg[0] = (uint8_t)(cell % COLUMNS);
    arg[1] = (uint8_t)(cell / COLUMNS);
    walk_to_target();
}

/* The two searches, in the box at 0xB058. */
static void search_turn(void)
{
    uint8_t n;

    if (!search_begin())
        return;
    text_box(0xB058);
    waits = WAITS_YES;
    do {
        pointer_frame();
        n = pressed() ? place_of(ORIG(0xB07D)) : 0xFF;
    } while (n == 0xFF);
    waits = WAITS_NOT;
    if (n)
        search_treasure();
    else
        search_traps();
    ask_room();
}

/* The four arrows of the list are west, south, north and east. */
static const uint8_t arrows[4] = { WAY_WEST, WAY_SOUTH, WAY_NORTH, WAY_EAST };

static void click(void)
{
    uint8_t n = place_of(ORIG(0xB57B));

    if (n == 0xFF) {
        floor_click();
        return;
    }
    if (n < 4) {
        after_step(step(arrows[n]), arrows[n]);
        return;
    }
    switch (n) {
    case 4:
        search_turn();
        return;
    case 5:
        turn_end();
        return;
    case 6:
        map_show();
        break;
    case 7:
        magic_turn();
        break;
    case 8:
        attack_turn();
        break;
    default:
        doors_open();
    }
    ask_room();
}

static void hero_turn(uint8_t n)
{
    over = 1;
    me = n;
    hero = heroes + n;
    if (!hero->alive)
        return;
    if (!turn_begin(n))
        return;
    ask_room();
    room_fresh();
    dice_roll();
    while (!over) {
        room_fresh();
        waits = WAITS_TURN;
        pointer_frame();
        if (walk) {
            --walk;
            after_step(step(walk_way), walk_way);
        } else if (pressed()) {
            waits = WAITS_NOT;
            click();
        }
        waits = WAITS_NOT;
        if (over)
            break;
        room_event();
        if (trap)
            trap_springs();
    }
}

void *quest_play(void)
{
    uint8_t i;

    /* the briefing */
    FAR(figures_hide, BANK_VIEW);
    screen_draw_hidden();
    screen_clear();
    quest_open(quest);
    text_run(SCRATCH);
    screen_show();
    waits = WAITS_FIRE;
    fire_wait_off();
    do {
        frame();
        keys_read();
    } while (!(keys & KEY_FIRE));
    fire_wait_off();
    waits = WAITS_NOT;
    quest_begin();
    song(1);
    for (;;) {
        for (i = 0; i != HEROES; ++i)
            hero_turn(i);
        if (!quest_goes_on())
            break;
        FAR(figures_hide, BANK_VIEW);
        morcar();
        if (!quest_goes_on())
            break;
        screen_draw_hidden();           /* the frame, for a turn that starts with a box */
        screen_from(PAGE_FRAME);
        screen_show();
    }
    return 0;
}
