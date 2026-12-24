#include "../game_lib.h"
#include <assert.h>
#include <stdio.h>

static void interact(Game *g, WorldKind kind, int index) {
    WorldObject objects[MAX_WORLD_OBJECTS];
    int i, n = game_world_objects(g, objects);
    for(i=0;i<n;i++) {
        WorldObject *o = &objects[i];
        if(o->kind == kind && o->index == index) {
            g->playerX = (float)(o->x + o->w/2);
            g->playerY = (float)(o->y + o->h/2);
            game_world_interact(g);
            return;
        }
    }
    assert(0 && "object missing");
}

static void test_burnt_meat(void) {
    Game g;
    int i, k;
    for (k=0; k<2; ++k) {
        Item raw = k ? Beef : Pork;
        game_init(&g, DEFAULT_GOAL, 1);
        g.stock[raw]=1;
        interact(&g, WorldPan, 0);
        for(i=0;i<20;++i) game_tick(&g);
        assert(g.pan[0].state==Ready);
        interact(&g, WorldPan, 0);
        assert(g.selectedItem==(k ? Steak : PorkChop));
        interact(&g, WorldTrash, 0);
        g.stock[raw]=2;
        interact(&g, WorldPan, 0);
        for(i=0;i<21;++i) game_tick(&g);
        assert(g.pan[0].state==Burnt && g.pan[0].elapsed==21);
        interact(&g, WorldPan, 0);
        assert(g.selectedItem==(int)raw && g.pan[0].state==Burnt);
        interact(&g, WorldStorage, 0);
        for(i=0;i<5;++i) game_tick(&g);
        assert(g.pan[0].state==Burnt && g.pan[0].elapsed==21);
        interact(&g, WorldPan, 0);
        assert(g.selectedItem==BurntMeat && g.pan[0].state==Idle);
        interact(&g, WorldTable, 0);
        interact(&g, WorldStorage, 1);
        interact(&g, WorldPan, 0);
        assert(g.stock[BurntMeat]==1 && g.money==100 && !g.storageCount[1]);
        interact(&g, WorldTrash, 0);
        assert(g.stock[BurntMeat]==0 && g.selectedItem==-1);
        interact(&g, WorldStorage, 0);
        interact(&g, WorldPan, 0);
        assert(g.pan[0].state==Working);
    }
    game_init(&g,DEFAULT_GOAL,2);
    g.kitchenCount=MAX_KITCHEN;
    g.stock[Pork]=MAX_KITCHEN;
    for(i=0;i<MAX_KITCHEN;i++) interact(&g,WorldPan,i);
    for(i=0;i<DAY_SECONDS-1;i++) game_tick(&g);
    for(i=0;i<g.tables;i++) g.customers[i].occupied=0;
    game_tick(&g);
    for(i=0;i<MAX_KITCHEN;i++) {
        assert(g.phase==Playing && g.pan[i].state==Burnt);
        interact(&g,WorldPan,i);
        game_tick(&g);
        assert(g.phase==Playing && g.selectedItem==BurntMeat);
        interact(&g,WorldTrash,0);
        game_tick(&g);
    }
    assert(g.phase==UpgradeMenu);
    game_next_day(&g);
    assert(g.phase==Playing && g.day==2 && g.stock[BurntMeat]==0);
    puts("PASS: pork/beef, 20/21 seconds, pickup, trash only, pan reuse, multi-pan cleanup before upgrades.");
}

int main(void) {
    test_burnt_meat();
    Game g;
    int i, j, n;
    WorldObject objects[MAX_WORLD_OBJECTS];
    game_init(&g, DEFAULT_GOAL, 123);
    game_add_bonus(&g);
    assert(g.money==1100.0 && g.phase==Playing && g.served==0);
    for(i=0;i<DAY_SECONDS-1;i++) game_tick(&g);
    assert(g.seconds==59 && g.phase==Playing && g.customers[0].occupied);
    game_tick(&g);
    assert(g.seconds==60 && g.phase==Won && g.served==0);
    game_add_bonus(&g);
    assert(g.money==1100.0);
    game_reset(&g, DEFAULT_GOAL);
    g.money=0;
    game_add_bonus(&g);
    assert(g.money==1000.0 && g.phase==Playing);
    g.seconds=DAY_SECONDS-1;
    game_tick(&g);
    assert(g.phase==Playing && g.money==1000.0);
    game_add_bonus(&g);
    assert(g.phase==Won && g.money==2000.0);
    g.money=1000.0;
    g.phase=UpgradeMenu;
    game_add_bonus(&g);
    assert(g.money==1000.0 && g.phase==UpgradeMenu);
    game_reset(&g, DEFAULT_GOAL);
    g.money=986.0;
    g.customers[0].mainDish=Steak;
    g.customers[0].drink=-1;
    g.stock[Steak]=1;
    assert(game_serve(&g,0) && g.phase==Playing && g.money==1001.0);
    g.seconds=DAY_SECONDS-1;
    for(i=0;i<g.tables;i++) g.customers[i].occupied=0;
    game_tick(&g);
    assert(g.phase==Won);
    game_reset(&g, DEFAULT_GOAL);
    g.money=1001;
    g.customers[0].broken=1;
    g.customers[0].occupied=0;
    assert(game_repair(&g,0) && g.money==991);
    g.seconds=DAY_SECONDS-1;
    game_tick(&g);
    assert(g.phase==Playing);
    g.customers[1].mainDish=Steak;
    g.customers[1].drink=-1;
    g.stock[Steak]=1;
    assert(game_serve(&g,1) && g.money==1006 && g.phase==Won);
    puts("PASS: bonus, threshold, phase guards and regular service win.");
    game_init(&g, DEFAULT_GOAL, 123);
    assert(g.plants==20 && g.pigCount==15 && g.cowCount==15);
    assert(g.kitchenCount==1 && DAY_SECONDS==60);
    interact(&g, WorldMelon, 0);
    assert(g.stock[Watermelon]==1 && g.selectedItem==Watermelon);
    interact(&g, WorldApple, 0);
    assert(g.stock[Apple]==0);
    interact(&g, WorldStorage, 0);
    assert(g.selectedItem==-1 && g.storageCount[0]==1);
    interact(&g, WorldStorage, 0);
    assert(g.selectedItem==Watermelon);
    interact(&g, WorldBlender, 0);
    assert(g.selectedItem==-1 && g.blender[0].state==Working);
    for(i=0;i<5;i++) game_tick(&g);
    assert(g.blender[0].state==Ready);
    interact(&g, WorldBlender, 0);
    assert(g.selectedItem==MelonJuice);
    interact(&g, WorldTrash, 0);
    assert(g.selectedItem==-1 && g.stock[MelonJuice]==0);
    interact(&g, WorldPig, 0);
    assert(g.stock[Pork]==2 && g.selectedItem==Pork);
    interact(&g, WorldPan, 0);
    interact(&g, WorldStorage, 1);
    for(i=0;i<10;i++) game_tick(&g);
    assert(g.pan[0].state==Ready);
    interact(&g, WorldPan, 0);
    assert(g.selectedItem==PorkChop);
    g.customers[0].mainDish=PorkChop;
    g.customers[0].drink=-1;
    interact(&g, WorldTable, 0);
    assert(g.selectedItem==-1 && g.money==115.0);
    puts("PASS: harvest, one item type, hand icon state, storage, trash, cooking and serving.");

    g.seconds=DAY_SECONDS-1;
    g.customers[0].occupied=0;
    g.customers[1].occupied=1;
    g.customers[1].waited=0;
    g.customers[2].occupied=0;
    g.blender[0].state=Ready;
    g.blender[0].ingredient=Apple;
    g.blender[0].elapsed=5;
    game_tick(&g);
    assert(g.seconds==60 && g.phase==Playing);
    assert(!g.customers[0].occupied && !g.customers[2].occupied);
    assert(g.blender[0].state==Ready && g.storageCount[1]==1);
    g.customers[1].occupied=0;
    game_tick(&g);
    assert(g.phase==UpgradeMenu && g.storageCount[1]==1 && g.blender[0].state==Ready);
    assert(game_cost(&g, Kitchen)==50);
    g.money=1000;
    assert(game_upgrade(&g, Kitchen) && g.kitchenCount==2);
    assert(game_cost(&g, Kitchen)==60);
    assert(game_upgrade(&g, Kitchen) && g.kitchenCount==3);
    assert(!game_upgrade(&g, Kitchen));
    game_next_day(&g);
    assert(g.phase==Playing && g.day==2 && g.seconds==0 && g.melons[0].daysRemaining==1);
    for(i=0;i<MAX_KITCHEN;i++) assert(g.pan[i].state==Idle && g.blender[i].state==Idle);
    for(i=0;i<2;i++) assert(g.storageItem[i]==-1 && g.storageCount[i]==0);
    puts("PASS: closing service, no new customers, kitchen upgrade and next-day cleanup.");
    g.stock[Apple]=1;
    interact(&g,WorldBlender,2);
    assert(g.blender[2].state==Working && g.blender[0].state==Idle);
    for(i=0;i<5;i++) game_tick(&g);
    interact(&g,WorldBlender,2);
    assert(g.selectedItem==AppleJuice);
    puts("PASS: upgraded appliances operate independently.");

    g.plants=MAX_PLANTS;
    g.pigCount=g.cowCount=MAX_ANIMALS;
    g.tables=MAX_TABLES;
    n=game_world_objects(&g, objects);
    assert(n==MAX_WORLD_OBJECTS);
    for(i=0;i<n;i++) {
        WorldObject a=objects[i];
        assert(a.x>=25 && a.y>=105 && a.x+a.w<=1255 && a.y+a.h<=698);
        for(j=i+1;j<n;j++) {
            WorldObject b=objects[j];
            assert(a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y);
        }
    }
    puts("PASS: maximum-upgrade object capacity, boundaries and non-overlapping collision rectangles.");
    return 0;
}
