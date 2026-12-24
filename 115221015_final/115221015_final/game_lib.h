#ifndef GAME_LIB_H
#define GAME_LIB_H
#include "data_format.h"

#define MAX_WORLD_OBJECTS \
    (2 * MAX_PLANTS + 2 * MAX_ANIMALS + MAX_TABLES \
    + 2 * MAX_KITCHEN + 3)

typedef enum {
    WorldMelon,
    WorldApple,
    WorldPig,
    WorldCow,
    WorldPan,
    WorldBlender,
    WorldTable,
    WorldStorage,
    WorldTrash
} WorldKind;

typedef struct {
    WorldKind kind;
    int index;
    int x, y;
    int w, h;
} WorldObject;


#ifdef __cplusplus
extern "C" {
#endif

    int game_world_objects(const Game* g, WorldObject* out);

    void game_world_move(Game* g, int dx, int dy, float dt);

    int game_world_nearest(const Game* g,
        const WorldObject* objects,
        int count);

    void game_world_interact(Game* g);

void game_init(Game *g, int goal, unsigned int seed);
void game_reset(Game *g, int goal);
void game_tick(Game *g);
int game_harvest(Game *g, int melon, int index);
int game_butcher(Game *g, int pig, int index);
int game_start_pan(Game *g, Item item);
int game_start_blender(Game *g, Item item);
int game_collect_pan(Game *g);
int game_collect_blender(Game *g);
void game_add_bonus(Game *g);
int game_serve(Game *g, int table);
int game_repair(Game *g, int table);
int game_upgrade(Game *g, Upgrade type);
void game_next_day(Game *g);
int game_cost(const Game *g, Upgrade type);
const char *game_item_name(int item);

#ifdef __cplusplus
}
#endif
#endif
