#ifndef DATA_FORMAT_H
#define DATA_FORMAT_H

#define DAY_SECONDS 180
#define MAX_TABLES 12
#define MAX_PLANTS 30
#define MAX_ANIMALS 30
#define DEFAULT_GOAL 1000
#define MAX_KITCHEN 3

typedef enum { Pork, Beef, Watermelon, Apple, PorkChop, Steak, MelonJuice, AppleJuice, BurntMeat, ItemCount } Item;
typedef enum {
    Farmland,
    Restaurant,
    Ranch,
    Kitchen
} Upgrade;
typedef enum { Playing, UpgradeMenu, Won } Phase;
typedef enum { Idle, Working, Ready, Burnt } StationState;

typedef struct {
    int occupied, broken, mainDish, drink;
    int waited, arrivalDelay;

    int mainDelivered;
    int drinkDelivered;

} Customer;
typedef struct {
    StationState state;
    int ingredient, elapsed;
} Station;
typedef struct { int daysRemaining; } Animal;
typedef struct { int daysRemaining, regrowDays; } Plant;

typedef struct {
    double money;
    float playerX, playerY;
    int selectedItem;
    int storageItem[2];
    int storageCount[2];
    int goal, day, seconds, served, lost;
    int stock[ItemCount];
    int tables, plants, ranchCapacity, pigCount, cowCount;
    Customer customers[MAX_TABLES];
    Animal pigs[MAX_ANIMALS], cows[MAX_ANIMALS];
    Plant melons[MAX_PLANTS], apples[MAX_PLANTS];
    Station pan[MAX_KITCHEN];
    Station blender[MAX_KITCHEN];

    int kitchenCount;
    Phase phase;
    char message[200];
    unsigned int randomState;
} Game;

#endif
