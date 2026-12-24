#include "game_lib.h"
#include <stdio.h>
#include <string.h>


static int min_int(int a, int b) { return a < b ? a : b; }
static void message(Game *g, const char *s) { snprintf(g->message, sizeof(g->message), "%s", s); }

static unsigned int random_next(Game *g) {
    g->randomState = g->randomState * 1664525u + 1013904223u;
    return g->randomState >> 16;
}
static void empty_customer(Customer *c, int delay) {
    memset(c, 0, sizeof(*c));
    c->mainDish = c->drink = -1;
    c->arrivalDelay = delay;
}
static void spawn(Game *g, Customer *c) {
    int type = (int)(random_next(g) % 3u);
    empty_customer(c, 0);
    c->occupied = 1;
    if (type != 1) c->mainDish = PorkChop + (int)(random_next(g) % 2u);
    if (type != 0) c->drink = MelonJuice + (int)(random_next(g) % 2u);
}
static void empty_station(Station *s) {
    s->state = Idle;
    s->ingredient = -1;
    s->elapsed = 0;
}
void game_init(Game *g, int goal, unsigned int seed) {
    memset(g, 0, sizeof(*g));
    g->randomState = seed;
    game_reset(g, goal);
}
void game_reset(Game *g, int goal) {
    int i;
    unsigned int seed = g->randomState;
    memset(g, 0, sizeof(*g));
    g->randomState = seed;
    g->money = 100.0;
    g->playerX = 460;
    g->playerY = 350;
    g->selectedItem = -1;

    g->storageItem[0] = -1;
    g->storageItem[1] = -1;

    g->storageCount[0] = 0;
    g->storageCount[1] = 0;
    g->goal = goal < 100 ? 100 : goal;
    g->day = 1;
    g->tables = 3;
    g->plants = 20;

    g->ranchCapacity = 20;

    g->pigCount = 15;
    g->cowCount = 15;
    for (i = 0; i < MAX_PLANTS; i++) {
        g->melons[i].regrowDays = 2;
        g->apples[i].regrowDays = 1;
    }
    for (i = 0; i < MAX_TABLES; i++) empty_customer(&g->customers[i], 0);
    for (i = 0; i < g->tables; i++) spawn(g, &g->customers[i]);
    g->kitchenCount = 1;

    for (i = 0; i < MAX_KITCHEN; i++) {

        empty_station(&g->pan[i]);
        empty_station(&g->blender[i]);
    }
    g->phase = Playing;
    message(g, "歡迎！使用 WASD 移動，靠近物件按 E 互動。");
}
const char* game_item_name(int item)
{
    static const char* names[ItemCount] = {
        "豬肉",
        "牛肉",
        "西瓜",
        "蘋果",
        "豬排",
        "牛排",
        "西瓜汁",
        "蘋果汁",
        "焦肉"
    };

    return item >= 0 && item < ItemCount
        ? names[item] : "無";
}
static void update_station(Game *g, Station *s, int isPan) {
    if (s->state == Idle || s->state == Burnt) return;

    if (!isPan && s->state == Ready) return;
    s->elapsed++;
    if (isPan && s->elapsed > 20) {
        s->state = Burnt;
        message(g, "肉燒焦了！請空手靠近煎鍋，按 E 取出，再拿到垃圾桶丟掉。");
    } else if (s->elapsed >= (isPan ? 10 : 5)) s->state = Ready;
}
static void clear_kitchen(Game* g)
{
    int i;


    for (i = 0; i < MAX_KITCHEN; i++) {

        empty_station(&g->pan[i]);
        empty_station(&g->blender[i]);
    }


    for (i = 0; i < 2; i++) {

        g->storageItem[i] = -1;
        g->storageCount[i] = 0;
    }
}
static void check_win(Game* g);

void game_tick(Game* g)
{
    int i;
    int remainingCustomers = 0;

    if (g->phase != Playing)
        return;


    if (g->seconds < DAY_SECONDS) {

        g->seconds++;

        if (g->seconds == DAY_SECONDS) {

            message(g,
                "營業時間結束！請完成剩餘客人的餐點。");
        }
    }


    for (i = 0; i < g->kitchenCount; i++) {

        update_station(g, &g->pan[i], 1);
        update_station(g, &g->blender[i], 0);
    }


    for (i = 0; i < g->tables; i++) {

        Customer* c = &g->customers[i];

        if (c->broken)
            continue;

        if (!c->occupied) {


            if (g->seconds < DAY_SECONDS) {

                if (c->arrivalDelay > 0)
                    c->arrivalDelay--;

                if (c->arrivalDelay == 0)
                    spawn(g, c);
            }
        }

        else {

            c->waited++;

            if (c->waited > 120) {

                c->occupied = 0;
                c->broken = 1;

                g->lost++;

                message(g,
                    "客人等太久，破壞桌子後離開了！");
            }
        }

        if (c->occupied)
            remainingCustomers++;
    }


    check_win(g);
    if (g->phase == Won) return;


    if (g->seconds >= DAY_SECONDS &&
        remainingCustomers == 0) {


        if (g->stock[BurntMeat] > 0) {
            message(g, "請將手上的焦肉拿到垃圾桶，按 E 丟棄後即可結算。");
            return;
        }
        for (i = 0; i < g->kitchenCount; ++i) {
            if (g->pan[i].state == Burnt) {
                message(g, "煎鍋裡還有焦肉，請先空手取出並丟進垃圾桶。");
                return;
            }
        }
        g->phase = UpgradeMenu;

        message(g,
            "今日營業結束！請選擇升級項目。");
    }
}
static int start_station(Game *g, Station *s, Item item, int isPan) {
    if (g->phase != Playing) return 0;
    if (!(isPan ? (item == Pork || item == Beef) : (item == Watermelon || item == Apple))) return 0;
    if (s->state != Idle) { message(g, "設備使用中，請先取出料理。"); return 0; }
    if (g->stock[item] == 0) { message(g, "食材不足。"); return 0; }
    g->stock[item]--;
    s->state = Working;
    s->ingredient = item;
    s->elapsed = 0;
    message(g, isPan ? "煎肉中，請於10至20秒內取出。" : "果汁製作中，需要5秒。");
    return 1;
}
static int held_item(const Game* g);

static int collect_station(Game *g, Station *s, int isPan) {
    int product;
    if (g->phase != Playing) return 0;
    if (isPan && s->state == Burnt) {
        if (held_item(g) != -1) {
            message(g, "請先放下手上的物品，再取出焦肉。");
            return 0;
        }
        g->stock[BurntMeat] = 1;
        g->selectedItem = BurntMeat;
        empty_station(s);
        message(g, "已取出焦肉，請靠近垃圾桶按 E 丟棄。");
        return 1;
    }
    if (s->state != Ready) { message(g, "料理尚未完成。"); return 0; }
    product = isPan ? (s->ingredient == Pork ? PorkChop : Steak) : (s->ingredient == Watermelon ? MelonJuice : AppleJuice);
    g->stock[product]++;
    empty_station(s);
    snprintf(g->message, sizeof(g->message), "已取出%s。", game_item_name(product));
    return 1;
}
int game_start_pan(Game* g, Item item)
{
    return start_station(g, &g->pan[0], item, 1);
}

int game_start_blender(Game* g, Item item)
{
    return start_station(g, &g->blender[0], item, 0);
}

int game_collect_pan(Game* g)
{
    return collect_station(g, &g->pan[0], 1);
}

int game_collect_blender(Game* g)
{
    return collect_station(g, &g->blender[0], 0);
}

int game_harvest(Game *g, int melon, int index) {
    Plant *p;
    if (g->phase != Playing || index < 0 || index >= g->plants) return 0;
    p = melon ? &g->melons[index] : &g->apples[index];
    if (p->daysRemaining > 0) { message(g, "水果尚未成熟。"); return 0; }
    p->daysRemaining = p->regrowDays;
    g->stock[melon ? Watermelon : Apple]++;
    message(g, melon ? "已採收一顆西瓜。" : "已採收一顆蘋果。");
    return 1;
}
int game_butcher(Game *g, int pig, int index) {
    Animal *animals;
    int *count, i;
    if (g->phase != Playing) return 0;
    animals = pig ? g->pigs : g->cows;
    count = pig ? &g->pigCount : &g->cowCount;
    if (index < 0 || index >= *count) return 0;
    if (animals[index].daysRemaining > 0) { message(g, "幼年動物需要一天才能長大。"); return 0; }
    for (i = index; i + 1 < *count; i++) animals[i] = animals[i + 1];
    (*count)--;
    g->stock[pig ? Pork : Beef] += 2;
    message(g, "已取得兩塊肉品。");
    return 1;
}
static void check_win(Game* g)
{
    if (g->seconds >= DAY_SECONDS && g->money > g->goal) {
        g->phase = Won;
        message(g, "恭喜達成經營目標！");
    }
}

void game_add_bonus(Game* g)
{
    if (g->phase != Playing) return;
    g->money += 1000.0;
    message(g, "已增加 1,000 元。");
    check_win(g);
}

int game_serve(Game* g, int table)
{
    Customer* c;
    double price;
    int delivered = 0;

    if (g->phase != Playing ||
        table < 0 || table >= g->tables)
        return 0;

    c = &g->customers[table];

    if (!c->occupied || c->broken)
        return 0;


    if (c->mainDish >= 0 &&
        !c->mainDelivered &&
        g->stock[c->mainDish] > 0) {

        g->stock[c->mainDish]--;
        c->mainDelivered = 1;
        delivered = 1;
    }


    if (c->drink >= 0 &&
        !c->drinkDelivered &&
        g->stock[c->drink] > 0) {

        g->stock[c->drink]--;
        c->drinkDelivered = 1;
        delivered = 1;
    }

    if (!delivered) {
        message(g, "手上的物品不是客人需要的餐點。");
        return 0;
    }


    if ((c->mainDish < 0 || c->mainDelivered) &&
        (c->drink < 0 || c->drinkDelivered)) {


        price = c->mainDish >= 0 &&
            c->drink >= 0 ? 20.0 : 15.0;


        if (c->waited > 90)
            price /= 2.0;

        g->money += price;
        g->served++;

        empty_customer(c, 1);

        snprintf(g->message,
            sizeof(g->message),
            "完成餐點！獲得 %.2f 元。", price);

        check_win(g);
    }

    else {

        message(g, "已送出部分餐點，請繼續準備！");
    }

    return 1;
}
int game_repair(Game *g, int table) {
    if (g->phase != Playing || table < 0 || table >= g->tables || !g->customers[table].broken) return 0;
    if (g->money < 10) { message(g, "修理餐桌需要10元。"); return 0; }
    g->money -= 10;
    empty_customer(&g->customers[table], 1);
    message(g, "餐桌已修復。");
    return 1;
}
int game_cost(const Game* g, Upgrade type)
{
    switch (type) {

    case Farmland:
        return 50 + (g->plants - 20) * 10;

    case Restaurant:
        return 50 + (g->tables - 3) * 10;

    case Ranch:
        return 50 + ((g->ranchCapacity - 20) / 2) * 10;

    case Kitchen:
        return 50 + (g->kitchenCount - 1) * 10;

    default:
        return 0;
    }
}
int game_upgrade(Game *g, Upgrade type) {
    int price, i;
    if (g->phase != UpgradeMenu ||
        type < Farmland || type > Kitchen)
        return 0;
    if ((type == Farmland && g->plants >= MAX_PLANTS) ||
        (type == Restaurant && g->tables >= MAX_TABLES) ||
        (type == Ranch && g->ranchCapacity >= MAX_ANIMALS) ||
        (type == Kitchen && g->kitchenCount >= MAX_KITCHEN)) {

        message(g, "此區域已達最大容量。");

        return 0;
    }
    price = game_cost(g, type);
    if (g->money < price) { message(g, "金錢不足，無法升級。"); return 0; }
    g->money -= price;
    switch (type) {
    case Farmland:
        g->melons[g->plants].daysRemaining = 0;
        g->apples[g->plants].daysRemaining = 0;
        g->plants++;
        break;
    case Restaurant: empty_customer(&g->customers[g->tables++], 0); break;
    case Ranch:
        g->ranchCapacity = min_int(MAX_ANIMALS, g->ranchCapacity + 2);
        for (i = 0; i < 2; i++) {
            if (g->pigCount < g->ranchCapacity) g->pigs[g->pigCount++].daysRemaining = 0;
            if (g->cowCount < g->ranchCapacity) g->cows[g->cowCount++].daysRemaining = 0;
        }
        break;
    case Kitchen:

        g->kitchenCount++;

        empty_station(&g->pan[g->kitchenCount - 1]);
        empty_station(&g->blender[g->kitchenCount - 1]);

        break;
    }
    message(g, "升級成功！可繼續升級或開始下一天。");
    return 1;
}
static void breed(Game *g, Animal *animals, int *count) {
    int adults = 0, births, i;
    for (i = 0; i < *count; i++) {
        if (animals[i].daysRemaining == 0) adults++;
        else animals[i].daysRemaining--;
    }
    births = min_int(adults / 2, g->ranchCapacity - *count);
    for (i = 0; i < births; i++) animals[(*count)++].daysRemaining = 1;
}
void game_next_day(Game *g) {
    int i;
    if (g->phase != UpgradeMenu) return;

    clear_kitchen(g);
    g->day++;
    g->seconds = 0;
    g->playerX = 460;
    g->playerY = 350;
    breed(g, g->pigs, &g->pigCount);
    breed(g, g->cows, &g->cowCount);
    for (i = 0; i < g->plants; i++) {
        if (g->melons[i].daysRemaining > 0) g->melons[i].daysRemaining--;
        if (g->apples[i].daysRemaining > 0) g->apples[i].daysRemaining--;
    }
    for (i = 0; i < g->tables; i++) if (!g->customers[i].broken) spawn(g, &g->customers[i]);
    g->phase = Playing;
    message(g, "新的一天開始了！");
}
static void world_add(WorldObject* out, int* n,
    WorldKind kind, int i,
    int x, int y, int w, int h)
{
    WorldObject* o = &out[(*n)++];

    o->kind = kind;
    o->index = i;
    o->x = x;
    o->y = y;
    o->w = w;
    o->h = h;
}

int game_world_objects(const Game* g, WorldObject* out)
{
    int i, n = 0;


    for (i = 0; i < g->plants; i++) {


        world_add(out, &n, WorldMelon, i,
            40 + i % 4 * 46,
            140 + i / 4 * 27, 26, 16);


        world_add(out, &n, WorldApple, i,
            230 + i % 4 * 46,
            140 + i / 4 * 27, 26, 16);
    }


    for (i = 0; i < g->pigCount; i++)
        world_add(out, &n, WorldPig, i,
            48 + i % 6 * 60,
            395 + i / 6 * 29, 34, 20);

    for (i = 0; i < g->cowCount; i++)
        world_add(out, &n, WorldCow, i,
            48 + i % 6 * 60,
            550 + i / 6 * 29, 34, 20);



    for (i = 0; i < g->kitchenCount; i++) {

        int stationY;

        if (i == 0)
            stationY = 170;
        else if (i == 1)
            stationY = 390;
        else
            stationY = 550;


        world_add(out, &n, WorldPan, i,
            430, stationY, 140, 80);


        world_add(out, &n, WorldBlender, i,
            590, stationY, 140, 80);
    }


    for (i = 0; i < g->tables; i++)
        world_add(out, &n, WorldTable, i,
            790 + i % 3 * 160,
            160 + i / 3 * 135, 90, 60);


    world_add(out, &n, WorldStorage, 0,
        430, 270, 60, 60);


    world_add(out, &n, WorldStorage, 1,
        590, 270, 60, 60);


    world_add(out, &n, WorldTrash, 0,
        690, 270, 40, 50);
    return n;
}
static int world_blocked(float x, float y,
    const WorldObject* objects, int n)
{
    int i;
    const float r = 9.0f;


    if (x - r < 25 || x + r > 1255 ||
        y - r < 105 || y + r > 698)
        return 1;


    for (i = 0; i < n; i++) {
        const WorldObject* o = &objects[i];

        if (x + r > o->x &&
            x - r < o->x + o->w &&
            y + r > o->y &&
            y - r < o->y + o->h)
            return 1;
    }

    return 0;
}

void game_world_move(Game* g, int dx, int dy, float dt)
{
    WorldObject objects[MAX_WORLD_OBJECTS];
    float d, sx, sy;
    int n, i;

    if (g->phase != Playing || dt <= 0)
        return;

    if (dt > 0.1f)
        dt = 0.1f;

    dx = (dx > 0) - (dx < 0);
    dy = (dy > 0) - (dy < 0);

    d = 220.0f * dt;


    if (dx && dy)
        d *= 0.70710678f;

    sx = dx * d / 5;
    sy = dy * d / 5;

    n = game_world_objects(g, objects);

    for (i = 0; i < 5; i++) {
        if (!world_blocked(g->playerX + sx,
            g->playerY, objects, n))
            g->playerX += sx;

        if (!world_blocked(g->playerX,
            g->playerY + sy, objects, n))
            g->playerY += sy;
    }
}
int game_world_nearest(const Game* g,
    const WorldObject* objects, int count)
{
    int i, best = -1;
    float bestD = 40.0f * 40.0f;

    for (i = 0; i < count; i++) {
        const WorldObject* o = &objects[i];
        float dx = 0, dy = 0, d;

        if (g->playerX < o->x)
            dx = o->x - g->playerX;
        else if (g->playerX > o->x + o->w)
            dx = g->playerX - o->x - o->w;

        if (g->playerY < o->y)
            dy = o->y - g->playerY;
        else if (g->playerY > o->y + o->h)
            dy = g->playerY - o->y - o->h;

        d = dx * dx + dy * dy;

        if (d < bestD) {
            best = i;
            bestD = d;
        }
    }

    return best;
}
static int held_item(const Game* g)
{
    int i;

    for (i = 0; i < ItemCount; i++) {
        if (g->stock[i] > 0)
            return i;
    }

    return -1;
}
static int can_hold(const Game* g, int item)
{
    int held = held_item(g);


    return held == -1 || held == item;
}
static void storage_interact(Game* g, int table)
{
    int held = held_item(g);


    if (g->storageCount[table] == 0) {

        if (held == -1) {
            message(g, "工作桌上沒有物品。");
            return;
        }

        g->storageItem[table] = held;
        g->storageCount[table] = g->stock[held];

        g->stock[held] = 0;

        message(g, "已將物品放在工作桌上。");
    }


    else if (held == -1) {

        int item = g->storageItem[table];

        g->stock[item] += g->storageCount[table];

        g->storageItem[table] = -1;
        g->storageCount[table] = 0;

        message(g, "已拿起工作桌上的物品。");
    }


    else if (held == g->storageItem[table]) {

        g->storageCount[table] += g->stock[held];
        g->stock[held] = 0;

        message(g, "已合併存放相同物品。");
    }

    else {

        message(g, "工作桌已有其他物品。");
    }
}
void game_world_interact(Game* g)
{
    WorldObject objects[MAX_WORLD_OBJECTS];
    WorldObject o;

    int n, i, held, product;

    if (g->phase != Playing)
        return;

    n = game_world_objects(g, objects);
    i = game_world_nearest(g, objects, n);

    if (i < 0) {
        message(g, "請靠近物件再互動。");
        return;
    }

    o = objects[i];
    held = held_item(g);
    if (held == BurntMeat && o.kind != WorldTrash) {
        message(g, "焦肉只能丟進垃圾桶，請靠近垃圾桶按 E。");
        return;
    }

    switch (o.kind) {


    case WorldMelon:

        if (can_hold(g, Watermelon))
            game_harvest(g, 1, o.index);
        else
            message(g, "請先放下手上的物品。");

        break;


    case WorldApple:

        if (can_hold(g, Apple))
            game_harvest(g, 0, o.index);
        else
            message(g, "請先放下手上的物品。");

        break;


    case WorldPig:

        if (can_hold(g, Pork))
            game_butcher(g, 1, o.index);
        else
            message(g, "請先放下手上的物品。");

        break;


    case WorldCow:

        if (can_hold(g, Beef))
            game_butcher(g, 0, o.index);
        else
            message(g, "請先放下手上的物品。");

        break;


    case WorldPan:
    {
        Station* s = &g->pan[o.index];

        if (s->state == Idle) {

            if (held == Pork || held == Beef)
                start_station(g, s, (Item)held, 1);
            else
                message(g, "請拿著生肉來料理。");
        }

        else if (s->state == Burnt) {
            collect_station(g, s, 1);
        }
        else if (s->state == Ready) {

            product = s->ingredient == Pork
                ? PorkChop : Steak;

            if (can_hold(g, product))
                collect_station(g, s, 1);
            else
                message(g, "請先放下手上的物品。");
        }

        else
            message(g, "肉品尚未煎熟。");

        break;
    }

    case WorldBlender:
    {
        Station* s = &g->blender[o.index];

        if (s->state == Idle) {

            if (held == Watermelon || held == Apple)
                start_station(g, s, (Item)held, 0);
            else
                message(g, "請拿著水果來製作果汁。");
        }

        else if (s->state == Ready) {

            product = s->ingredient == Watermelon
                ? MelonJuice : AppleJuice;

            if (can_hold(g, product))
                collect_station(g, s, 0);
            else
                message(g, "請先放下手上的物品。");
        }

        else
            message(g, "果汁尚未完成。");

        break;
    }


    case WorldTable:

        if (g->customers[o.index].broken)
            game_repair(g, o.index);
        else
            game_serve(g, o.index);

        break;


    case WorldStorage:

        storage_interact(g, o.index);

        break;

    case WorldTrash:

        if (held >= 0 && held < ItemCount) {


            g->stock[held] = 0;

            g->selectedItem = -1;

            message(g, held == BurntMeat ? "已丟掉焦肉，可以繼續料理了。" : "已將手上的物品丟棄。");
        }

        else {

            message(g, "手上沒有可以丟棄的物品。");
        }

        break;

    }


    g->selectedItem = held_item(g);
}
