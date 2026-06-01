#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#include <unistd.h>
#include <windows.h>
#include <conio.h>
#include <time.h>

/* ================= GLOBAL VARIABLES ================= */
#define MAX_LEN 50
#define FILE_USERS "users.txt"
#define FILE_SCORES "scores.txt"

#define RARE_POOL_SIZE 12
#define EPIC_POOL_SIZE 12
#define LEG_POOL_SIZE 12
#define ITEM_COUNT (RARE_POOL_SIZE + EPIC_POOL_SIZE + LEG_POOL_SIZE)

#ifdef _WIN32
#define CLEAR "cls"
#else
#define CLEAR "clear"
#endif

int coins = 10000000;
int pity = 0;
int owned[ITEM_COUNT] = {0};
char currentUser[MAX_LEN];
bool surrenderFlag = false;

/* ================= DATA STRUCTURES ================= */
typedef struct {
    char username[MAX_LEN];
    char password[MAX_LEN];
} User;

typedef struct {
    char username[MAX_LEN];
    int score;
} ScoreEntry;

typedef enum { RARITY_RARE = 0, RARITY_EPIC = 1, RARITY_LEGENDARY = 2 } Rarity;

typedef struct {
    int id;
    char name[48];
    Rarity rarity;
} Item;

typedef struct {
    const char *name;
    const char **frames[3];
    int width;
    int height;
} Character;

typedef struct {
    int maxHP, hp, atk, def;
    float crit;
} Stats;

typedef struct {
    Stats base;
    Stats local;
} Player;

typedef enum {
    EASY,
    MINI,
    BOSS,
    FINAL
} EnemyType;

typedef struct {
    char name[32];
    Stats stat;
    EnemyType type;
} Enemy;

typedef enum {
    SLOT_ARMOR,
    SLOT_WEAPON,
    SLOT_RING
} EquipSlot;

typedef struct {
    int itemId;
    Rarity rarity;
    EquipSlot slot;
} EquippedItem;

EquippedItem equippedArmor = { -1, RARITY_RARE, SLOT_ARMOR };
EquippedItem equippedWeapon = { -1, RARITY_RARE, SLOT_WEAPON };
EquippedItem equippedRings[2] = {
    { -1, RARITY_RARE, SLOT_RING },
    { -1, RARITY_RARE, SLOT_RING }
};

Item rarePool[RARE_POOL_SIZE];
Item epicPool[EPIC_POOL_SIZE];
Item legendPool[LEG_POOL_SIZE];
Item allItems[ITEM_COUNT];

/* ================= CHARACTER FRAMES ================= */
const char *camelF1[] = {
"              ,,__ ",
"    ..  ..   / o._)",
"   /--'/--\\  \\-'| ",
"  /        \\_/ / ",
".'\\  \\__\\  )__.'",
"  /\\ |  / /|   ",
" // \\\\ // \\\\  ",
" '-' '-'-' '-' ",
NULL
};
const char *camelF2[] = {
"              ,,__ ",
"    ..  ..   / o._)",
"   /--'/--\\  \\-'| ",
"  /        \\_/ / ",
".'\\  \\__\\  )__.'",
"   \\ |   \\ |  ",
"   |||   |||  ",
"   '-''  '-'' ",
NULL
};
const char *camelF3[] = {
"              ,,__ ",
"    ..  ..   / x _)",
"   /--'/--\\  \\-'| ",
"  /        \\_/ / ",
".'\\  \\__\\  )__.'",
"   \\ |   \\ |  ",
"   |||   |||  ",
"   '-''  '-'' ",
NULL
};
const char *dogF1[] = {
"               ;~~,__  ",
":-....,-------'`-'._.'",
" `-,,,  ,       ,'~~' ",
"    ; ,'~.__;  /      ",
"    :| :|  :| :|      ",
"    `-'`-' `-'`-'      ",
NULL
};
const char *dogF2[] = {
"              .--~~,__",
":-....,-------`~~'._.'",
" `-,,,  ,_      ;'~U' ",
" _,-' ,'`-__; '--.    ",
"(_/'~~      ''''(;    ",
"                      ",
NULL
};
const char *dogF3[] = {
"               ;~~,__  ",
":-....,-------'`-x._.'",
" `-,,,  ,       ,'~~' ",
"    ; ,'~.__;  /      ",
"    :| :|  :| :|      ",
"    `-'`-' `-'`-'      ",
NULL
};
const char *rabF1[] = {
"        ((`\\         ",
"     ___ \\\\ '--._    ",
"   .'`   `'    o  )  ",
"  /    \\   '. __.'   ",
" _|    /_  \\ \\_\\_    ",
"{_\\______\\-'\\__\\_\\  ",
NULL
};
const char *rabF2[] = {
"        ((`\\         ",
"    ___ \\\\ '--._    ",
"  .'`   `'    o  )  ",
"_/    \\   '. __.'   ",
"{_|   / __ / / /    ",
" / /     /_/_/      ",
"/_/                 ",
NULL
};
const char *rabF3[] = {
"        ((`\\         ",
"     ___ \\\\ '--._    ",
"   .'`   `'    x  )  ",
"  /    \\   '. __.'   ",
" _|    /_  \\ \\_\\_    ",
"{_\\______\\-'\\__\\_\\  ",
NULL
};

/* ================= ENEMY FRAMES ================= */
const char *easyAlive[] = {
"      ,_,                ",
" / `'=) (='`\\           ",
"/.-.-.\\ /.-.-.\\          ",
"`      :      `          ",
NULL
};
const char *easyDead[] = {
"      x_x                ",
" / `'=) (='`\\           ",
"/.-.-.\\ /.-.-.\\          ",
"`      :      `          ",
NULL
};
const char *miniAlive[] = {
"       .-::;\\\\\\\\::,           ",
"   \\|\\<::`` \\\\\\\\\\':\\          ",
"/e )\\`    ||||  ,'.        ",
"  /_-` '-mm-````mm-`'-~==-    ",
NULL
};
const char *miniDead[] = {
"       .-::;\\\\\\\\::,           ",
"   \\|\\<::`` \\\\\\\\\\':\\          ",
"/x )\\`    ||||  ,'.        ",
"  /_-` '-mm-````mm-`'-~==-    ",
NULL
};
const char *bossAlive[] = {
"     (\"`-''-/\").___..--''\"`-._---_  ",
"     `6_ 6  )   `-.  (     ).`-.__.`) ",
"     (_Y_.)'  ._   )  `._ `. ``-..-'  ",
"_..`--'_..-_/  /--'_.'_/           ",
" ((((.-''   ((((.'  (((.-'            ",
NULL
};
const char *bossDead[] = {
"              __.-'`--._ _..._    __   __   ",
"         _.-'    .-/\";  `     `<._ `.'  `. ",
"     _.-' _.-.'x    \\                `() ) ",
"(_..-'  (<  x    ;_.._           ; `'   ",
"             `-._,_)'      `-..__..-'      ",
NULL
};

/* ================= BACKGROUND ELEMENTS ================= */
const char *clouds2[] = {
"         _--_        _--_   ",
"       (      )    (      ) ",
"      (________)  (________)",
NULL
};
const char *clouds3[] = {
"   _--_        _--_        _--_   ",
" (      )    (      )    (      ) ",
"(________)  (________)  (________)",
NULL
};

const char *doghouse[] = {
"  / _ \\                                  ",
" / / \\ \\                                 ",
"/ /   \\ \\                                ",
"| |   | |                                ",
"|_|   |_|                                ",
"     ,,,,                                ",
"    /____\\                               ",
NULL
};

Character charList[] = {
    {"Camel", {camelF1, camelF2, camelF3}, 20, 8},
    {"Dog", {dogF1, dogF2, dogF3}, 24, 6},
    {"Rabbit", {rabF1, rabF2, rabF3}, 20, 7}
};

int selectedChar = 0;



/* ================= UI SECTION ================= */
void RegisterUI() {
    system("cls");
    const char *asciiArt[] = {
        " ____  _____ ____ ___ ____ _____ _____ ____  ",
        "|  _ \\| ____/ ___|_ _/ ___|_   _| ____|  _ \\ ",
        "| |_) |  _|| |  _ | |\\___ \\ | | |  _| | |_) |",
        "|  _ <| |__| |_| || | ___) || | | |___|  _ < ",
        "|_| \\_\\_____\\____|___|____/ |_| |_____|_| \\_\\"
    };
    
    int lines = sizeof(asciiArt) / sizeof(asciiArt[0]);
    
    for (int i = 0; i < lines; i++) {
        printf("%s\n", asciiArt[i]);
    }    
    printf("\nSyarat: 8-20 Karakter, Huruf & Angka.\n");
    printf("Ketik '0' untuk batal.\n\n");
}

void LoginUI() {
    const char *loginArt[] = {
        "  _     ___   ____ ___ _   _ ",
        " | |   / _ \\ / ___|_ _| \\ | |",
        " | |  | | | | |  _ | ||  \\| |",
        " | |__| |_| | |_| || || |\\  |",
        " |_____\\___/ \\____|___|_| \\_|"
    };

    int lines = sizeof(loginArt) / sizeof(loginArt[0]);

    for (int i = 0; i < lines; i++) {
        printf("%s\n", loginArt[i]);
    }
    printf("\n");
}

/* ================= UTILS ================= */
bool checkSurrender() {
    if (kbhit()) {
        char ch = getch();
        if (ch == 'q' || ch == 'Q') {
            surrenderFlag = true;
            return true;
        }
    }
    return false;
}

void flushInput() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void gotoxy(int x, int y) {
    COORD c;
    c.X = x;
    c.Y = y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

void sleep1s() {
    Sleep(1000);
}

bool isValidComplex(const char *str) {
    int len = strlen(str);
    bool hasLetter = false, hasDigit = false;
    if (len < 8 || len > 20) return false;
    for (int i = 0; i < len; i++) {
        if (!isalnum(str[i])) return false;
        if (isalpha(str[i])) hasLetter = true;
        if (isdigit(str[i])) hasDigit = true;
    }
    return hasLetter && hasDigit;
}

bool isUsernameTaken(const char *username) {
    FILE *fp = fopen(FILE_USERS, "r");
    if (fp == NULL) return false;
    char fileUser[MAX_LEN], filePass[MAX_LEN];
    while (fscanf(fp, "%s %s", fileUser, filePass) != EOF) {
        if (strcmp(fileUser, username) == 0) {
            fclose(fp);
            return true;
        }
    }
    fclose(fp);
    return false;
}

const char* rarity_name(Rarity r) {
    return (r == RARITY_RARE) ? "Rare" : (r == RARITY_EPIC) ? "Epic" : "Legendary";
}

int chest_price(int type) {
    return (type == 0) ? 100 : (type == 1) ? 300 : 1000;
}

void applyEquipmentStats(Player *p) {
    p->local = p->base;

    // Armor
    if (equippedArmor.itemId != -1) {
        if (equippedArmor.rarity == RARITY_RARE) p->local.maxHP += 40;
        else if (equippedArmor.rarity == RARITY_EPIC) p->local.maxHP += 80;
        else p->local.maxHP += 160;
    }

    // Weapon
    if (equippedWeapon.itemId != -1) {
        if (equippedWeapon.rarity == RARITY_RARE) p->local.atk += 6;
        else if (equippedWeapon.rarity == RARITY_EPIC) p->local.atk += 12;
        else p->local.atk += 24;
    }

    // Rings
    for (int i = 0; i < 2; i++) {
        if (equippedRings[i].itemId != -1) {
            if (equippedRings[i].rarity == RARITY_RARE) {
                p->local.atk += 2;
                p->local.def += 4;
            } else if (equippedRings[i].rarity == RARITY_EPIC) {
                p->local.atk += 4;
                p->local.def += 8;
            } else {
                p->local.atk += 8;
                p->local.def += 16;
            }
        }
    }

    // Always set HP to max HP after applying equipment
    p->local.hp = p->local.maxHP;
}

EquipSlot getItemSlot(Item item) {
    if (strstr(item.name, "Armor")) return SLOT_ARMOR;
    if (strstr(item.name, "Ring")) return SLOT_RING;
    return SLOT_WEAPON;
}

void equipItem(Item item, Player *p) {
    EquipSlot slot = getItemSlot(item);

    if (slot == SLOT_ARMOR) {
        equippedArmor = (EquippedItem){item.id, item.rarity, SLOT_ARMOR};
    }
    else if (slot == SLOT_WEAPON) {
        equippedWeapon = (EquippedItem){item.id, item.rarity, SLOT_WEAPON};
    }
    else {
        // Rings (max 2)
        int idx = 0;
        if (equippedRings[0].itemId == -1) idx = 0;
        else if (equippedRings[1].itemId == -1) idx = 1;
        else {
            // Replace worst ring (lower rarity)
            idx = (equippedRings[0].rarity <= equippedRings[1].rarity) ? 0 : 1;
        }
        equippedRings[idx] = (EquippedItem){item.id, item.rarity, SLOT_RING};
    }

    applyEquipmentStats(p);
}

/* ================= DRAWING FUNCTIONS ================= */
void drawASCII(int x, int y, const char **lines) {
    int i = 0;
    while (lines[i] != NULL) {
        gotoxy(x, y + i);
        printf("%s", lines[i]);
        i++;
    }
}

void clearArea(int x, int y, int width, int height) {
    for (int i = 0; i < height; i++) {
        gotoxy(x, y + i);
        for (int j = 0; j < width; j++) putchar(' ');
    }
}

void drawCharacter(int x, int y, int frame, bool dead) {
    Character c = charList[selectedChar];
    int frameIdx = dead ? 2 : (frame % 2);
    clearArea(x, y, c.width + 5, c.height + 2);
    drawASCII(x, y, c.frames[frameIdx]);
}

void drawEnemy(int x, int y, EnemyType type, bool dead) {
    const char **enemyFrame;
    int height = 0;
    
    if (type == EASY) {
        enemyFrame = dead ? easyDead : easyAlive;
        height = 4;
    } else if (type == MINI) {
        enemyFrame = dead ? miniDead : miniAlive;
        height = 4;
    } else {
        enemyFrame = dead ? bossDead : bossAlive;
        height = 5;
    }
    
    clearArea(x, y, 50, height + 1);
    drawASCII(x, y, enemyFrame);
}

void drawBackground(int cloudFrame) {
    if (cloudFrame % 2 == 0) {
        clearArea(5, 1, 35, 3);
        drawASCII(5, 1, clouds3);
    } else {
        clearArea(5, 1, 35, 3);
        drawASCII(5, 1, clouds2);
    }
}

void drawGround() {
    gotoxy(0, 16);
    printf("================================================================================");
}

void drawDamageNumber(int x, int y, int damage) {
    gotoxy(x, y);
    printf("-%d HP", damage);
}

void clearDamageNumber(int x, int y) {
    gotoxy(x, y);
    printf("          ");
}

void drawUI(int day, Player *p, Enemy *e, const char *message) {
    // Day header at the very top
    gotoxy(0, 0);
    printf("===== DAY %d =====                                                             ", day);
    
    // Player stats (left side, below ground)
    gotoxy(0, 17);
    printf("[ YOUR STATUS ]          ");
    gotoxy(0, 18);
    printf("HP:  %d/%d             ", p->local.hp, p->local.maxHP);
    gotoxy(0, 19);
    printf("ATK: %d                 ", p->local.atk);
    gotoxy(0, 20);
    printf("DEF: %d                  ", p->local.def);
    
    gotoxy(25, 17);
    printf("|");
    gotoxy(25, 18);
    printf("|");
    gotoxy(25, 19);
    printf("|");
    gotoxy(25, 20);
    printf("|");   
    // Enemy stats (right side, below ground)
    if (e != NULL) {
        gotoxy(50, 17);
        printf("[ %s ]                    ", e->name);
        gotoxy(50, 18);
        printf("HP:  %d/%d       ", e->stat.hp, e->stat.maxHP);
        gotoxy(50, 19);
        printf("ATK: %d          ", e->stat.atk);
        gotoxy(50, 20);
        printf("DEF: %d          ", e->stat.def);
    } else {
        // Clear enemy area if no enemy
        gotoxy(50, 17);
        printf("                                   ");
        gotoxy(50, 18);
        printf("                                   ");
        gotoxy(50, 19);
        printf("                                   ");
        gotoxy(50, 20);
        printf("                                   ");
    }
    
    // Message area at bottom
    gotoxy(0, 22);
    printf("================================================================================");
    gotoxy(0, 23);
    printf("%s", message);
    for (int i = strlen(message); i < 80; i++) printf(" ");
    gotoxy(0, 24);
    printf("================================================================================");
}

void drawCharacterStatic(int x, int y, int frameIdx) {
    Character c = charList[selectedChar];
    clearArea(x, y, c.width + 5, c.height + 2);
    
    int actualHeight = c.height;
    if (selectedChar == 2) {
        if (frameIdx == 0) actualHeight = 6;
        else if (frameIdx == 1) actualHeight = 7;
    }
    
    for (int i = 0; i < actualHeight && c.frames[frameIdx][i] != NULL; i++) {
        gotoxy(x, y + i);
        printf("%s", c.frames[frameIdx][i]);
    }
}

void chooseCharacterMenu() {
    while (1) {
        system("cls");
        printf("=== CHOOSE YOUR COMPANION ===\n\n");
        for (int i = 0; i < 3; i++) {
            printf("[%d] %s\n", i + 1, charList[i].name);
            int j = 0;
            while (charList[i].frames[0][j] != NULL && j < 8) {
                printf("%s\n", charList[i].frames[0][j]);
                j++;
            }
            printf("\n");
        }
        printf("Select [1-3] or 0 to go back: ");
        int choice;
        if (scanf("%d", &choice) != 1) { flushInput(); continue; }
        if (choice == 0) return;
        if (choice >= 1 && choice <= 3) { selectedChar = choice - 1; return; }
    }
}

/* ================= ITEM & SAVE SYSTEM ================= */
void init_items() {
    const char* bases[12] = {
        "Behemoth Blade","Sinister Bow","Frosted Staff",
        "Onyx Armor","Rogue Armor","Sinners Armor",
        "Space Ring", "Mind Ring", "Time Ring",
        "Power Ring", "Reality Ring", "Soul Ring"
    };

    int id = 0;

    // Rare items
    for (int i = 0; i < 12; i++) {
        rarePool[i].id = id;
        rarePool[i].rarity = RARITY_RARE;
        snprintf(rarePool[i].name, sizeof(rarePool[i].name),
                 "%s (Rare)", bases[i]);
        allItems[id++] = rarePool[i];
    }

    // Epic items
    for (int i = 0; i < 12; i++) {
        epicPool[i].id = id;
        epicPool[i].rarity = RARITY_EPIC;
        snprintf(epicPool[i].name, sizeof(epicPool[i].name),
                 "%s (Epic)", bases[i]);
        allItems[id++] = epicPool[i];
    }

    // Legendary items
    for (int i = 0; i < 12; i++) {
        legendPool[i].id = id;
        legendPool[i].rarity = RARITY_LEGENDARY;
        snprintf(legendPool[i].name, sizeof(legendPool[i].name),
                 "%s (Legendary)", bases[i]);
        allItems[id++] = legendPool[i];
    }
}

void loadPlayerData(const char *username, Player *p) {
    char filename[100];
    sprintf(filename, "save_%s.txt", username);
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) return;
    fscanf(fp, "%d %d", &coins, &pity);
    for (int i = 0; i < ITEM_COUNT; i++) fscanf(fp, "%d", &owned[i]);
    fscanf(fp, "%d %d %d %d %f", &p->base.maxHP, &p->base.atk, &p->base.def, &p->base.hp, &p->base.crit);
    p->local = p->base;
    fclose(fp);
}

void savePlayerData(const char *username, Player *p) {
    char filename[100];
    sprintf(filename, "save_%s.txt", username);
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) return;
    fprintf(fp, "%d %d\n", coins, pity);
    for (int i = 0; i < ITEM_COUNT; i++) fprintf(fp, "%d ", owned[i]);
    fprintf(fp, "\n");
    fprintf(fp, "%d %d %d %d %f\n", p->base.maxHP, p->base.atk, p->base.def, p->base.hp, p->base.crit);
    fclose(fp);
}

/* ================= GAMEPLAY MECHANICS ================= */
Rarity roll_rarity_default_for_rare() {
    float r = (float)rand() / RAND_MAX;
    if (r < 0.80f) return RARITY_RARE;
    else if (r < 0.98f) return RARITY_EPIC;
    else return RARITY_LEGENDARY;
}

Rarity roll_rarity_for_rare_with_pity() {
    if (pity == 10) return RARITY_EPIC;
    if (pity == 25) return RARITY_LEGENDARY;
    return roll_rarity_default_for_rare();
}

Item draw_from_pool(Rarity r) {
    if (r == RARITY_RARE) return rarePool[rand() % RARE_POOL_SIZE];
    else if (r == RARITY_EPIC) return epicPool[rand() % EPIC_POOL_SIZE];
    else return legendPool[rand() % LEG_POOL_SIZE];
}

void buyChest(int type, Player *p) {
    int price = chest_price(type);
    if (coins < price) {
        printf("Coin tidak cukup! Butuh %d.\n", price);
        return;
    }
    coins -= price;
    if (type == 0) pity++;
    Rarity r = (type == 0) ? roll_rarity_for_rare_with_pity() : (type == 1) ? RARITY_EPIC : RARITY_LEGENDARY;
    Item got = draw_from_pool(r);
    owned[got.id]++;
    system("cls");
    printf("Coins: %d | Pity(Rare): %d\n", coins, pity);
    printf("\nKamu membuka %s Chest ! Dapat: %s [%s]\n", (type==0)?"Rare":(type==1)?"Epic":"Legendary", got.name, rarity_name(r));
    if (owned[got.id] > 1) printf("Duplikasi! Total: %d\n", owned[got.id]);
    
    if (type == 0 && pity == 25) pity = 0;
    printf("\n");
    savePlayerData(currentUser, p);
}

void showInventory() {
    system("cls");
    printf("Coins: %d | Pity(Rare): %d\n", coins, pity);
    printf("\n=== Inventory ===\n");
    int empty = 1;
    for (int i = 0; i < ITEM_COUNT; i++) {
        if (owned[i] > 0) {
            printf("%-30s | %-9s | x%d\n", allItems[i].name, rarity_name(allItems[i].rarity), owned[i]);
            empty = 0;
        }
    }
    if (empty) printf("(Kosong)\n");
    printf("=================\n\n");
    system("pause");
}

void EquipMenu(Player *p) {
    int choice;
    while (1) {
        system("cls");
        printf("=== EQUIP ITEMS ===\n");
        printf("Coins: %d\n\n", coins);

        int indexMap[ITEM_COUNT];
        int count = 0;

        for (int i = 0; i < ITEM_COUNT; i++) {
            if (owned[i] > 0) {
                printf("[%d] %s x%d\n", count + 1, allItems[i].name, owned[i]);
                indexMap[count++] = i;
            }
        }

        printf("0) Back\n");
        printf("Choose item: ");
        scanf("%d", &choice);
        flushInput();

        if (choice == 0) return;
        if (choice < 1 || choice > count) continue;

        equipItem(allItems[indexMap[choice - 1]], p);
        printf("Item equipped!\n");
        Sleep(1000);
    }
}

void UpgradeMenu(Player *p) {
    int c;
    while (1) {
        system("cls");
        printf("=== UPGRADE CHARACTER ===\n");
        printf("Coins: %d\n\n", coins);
        printf("1) Upgrade HP (+16)  - 300\n");
        printf("2) Upgrade ATK (+8)  - 400\n");
        printf("3) Upgrade DEF (+4)  - 350\n");
        printf("0) Back\n");
        printf("Choice: ");
        scanf("%d", &c);
        flushInput();

        if (c == 0) return;

        if (c == 1 && coins >= 300) {
            coins -= 300;
            p->base.maxHP += 16;
        } else if (c == 2 && coins >= 400) {
            coins -= 400;
            p->base.atk += 8;
        } else if (c == 3 && coins >= 350) {
            coins -= 350;
            p->base.def += 4;
        } else {
            printf("Coins not enough!\n");
            Sleep(1500);
            continue;
        }

        applyEquipmentStats(p);
        savePlayerData(currentUser, p);
        printf("Upgrade success!\n");
        Sleep(1500);
    }
}

void showLeaderboard() {
    FILE *fp;
    ScoreEntry entries[100], temp;
    int count = 0, i, j;
    system("cls");
    printf("\n====================================\n");
    printf("        PAPAN PERINGKAT (TOP)       \n");
    printf("====================================\n");
    fp = fopen(FILE_SCORES, "r");
    if (fp == NULL) {
        printf("\n[!] Belum ada data peringkat.\n");
        system("pause");
        return;
    }
    while (fscanf(fp, "%s %d", entries[count].username, &entries[count].score) != EOF) count++;
    fclose(fp);
    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - i - 1; j++) {
            if (entries[j].score < entries[j+1].score) {
                temp = entries[j];
                entries[j] = entries[j+1];
                entries[j+1] = temp;
            }
        }
    }
    printf("%-5s | %-20s | %-10s\n", "RANK", "USERNAME", "POIN");
    printf("------------------------------------\n");
    for (i = 0; i < count; i++) printf("#%-4d | %-20s | %-10d\n", i + 1, entries[i].username, entries[i].score);
    printf("------------------------------------\n");
    system("pause");
}

void Shop(Player *p) {
    int shopChoice;
    while (1) {
        system("cls");
        printf("Coins: %d | Pity(Rare): %d\n", coins, pity);
        printf("=== SHOP ===\n");
        printf("1) Rare Chest (100)\n");
        printf("2) Epic Chest (300)\n");
        printf("3) Legendary Chest (1000)\n");
        printf("0) Kembali\n");
        printf("Pilihan: ");
        if (scanf("%d", &shopChoice) != 1) { flushInput(); continue; }
        if (shopChoice == 0) break;
        if (shopChoice >= 1 && shopChoice <= 3) {
            buyChest(shopChoice - 1, p);
            system("pause");
        }
    }
}

/* ================= STORY ================= */
int storyEvent(int day, Player *p) {
    const char *stories[] = {
        "Kamu melanjutkan perjalanan dengan hati-hati.",
        "Hari ini terasa tenang, tanpa ancaman berarti.",
        "Kamu merenung dan mengatur strategi ke depan.",
        "Langkahmu mantap meski jalanan sunyi.",
        "Angin sejuk menemani perjalananmu.",
        "Tidak ada musuh hari ini, hanya ketenangan."
    };

    system("cls");
    drawUI(day, p, NULL, stories[rand() % 6]);
    drawBackground(0);
    drawGround();

    int animCounter = 0;
    int currentFrame = 0;
    int cloudFrame = 0;
    int i = 0;

    gotoxy(0, 25);
    printf("[ENTER] lanjut    [Q] Menyerah");

    while (1) {
        i++;
        animCounter++;

        if (animCounter >= 5) {
            currentFrame = !currentFrame;
            animCounter = 0;
        }

        if (i % 5 == 0) {
            cloudFrame = !cloudFrame;
            drawBackground(cloudFrame);
        }

        drawCharacter(10, 5, currentFrame, false);

        if (kbhit()) {
            char ch = getch();

            if (ch == 'q' || ch == 'Q') {
                gotoxy(0, 25);
                printf("Kamu menyerah...                   ");
                Sleep(1000);
                return 0;
            }

            if (ch == 13) {
                return 1; 
            }
        }
        Sleep(100);
    }
}


/* ================= BOOST ================= */
void boostChoice(Player *p, int day) {
    int c;
    system("cls");
    
    gotoxy(0, 0);
    printf("===== DAY %d - REST AREA =====                                                 ", day);
    drawBackground(0);
    drawCharacter(10, 5, 0, false);
    drawASCII(50, 5, doghouse);
    drawGround();
    
    gotoxy(0, 17);
    printf("HP: %d/%d | ATK: %d | DEF: %d                                                  ", 
           p->local.hp, p->local.maxHP, p->local.atk, p->local.def);
    gotoxy(0, 18);
    printf("                                                                                ");
    gotoxy(0, 19);
    printf("PILIH BOOST:                                                                    ");
    gotoxy(0, 20);
    printf("1. Fokus ATK (+5)                                                               ");
    gotoxy(0, 21);
    printf("2. Fokus DEF (+3)                                                               ");
    gotoxy(0, 22);
    printf("3. Istirahat (+20 HP)                                                           ");
    gotoxy(0, 23);
    printf("                                                                                ");
    gotoxy(0, 24);
    printf("Pilihan: ");
    scanf("%d", &c);
    flushInput();

    if (c == 1) {
        p->base.atk += 5;
        p->local.atk += 5;
        gotoxy(0, 25);
        printf("ATK meningkat +5!                                                               ");
    } else if (c == 2) {
        p->base.def += 3;
        p->local.def += 3;
        gotoxy(0, 25);
        printf("DEF meningkat +3!                                                               ");
    } else {
        p->local.hp += 20;
        if (p->local.hp > p->local.maxHP)
            p->local.hp = p->local.maxHP;
        gotoxy(0, 25);
        printf("HP pulih +20!                                                                   ");
    }
    savePlayerData(currentUser, p);
    Sleep(1500);
}

/* ================= ENEMY ================= */
Enemy createEnemy(EnemyType t, int day) {
    Enemy e;
    e.type = t;
    if (t == EASY) {
        sprintf(e.name, "Enemy");
        e.stat = (Stats){60,60,10,5,0.05};
    } else if (t == MINI) {
        sprintf(e.name, "Mini Boss");
        e.stat = (Stats){150 + day*2,150 + day*2,18 + day/2,10,0.10};
    } else if (t == BOSS) {
        sprintf(e.name, "Boss");
        e.stat = (Stats){280 + day*3,280 + day*3,32 + day/2,18,0.20};
    } else {
        sprintf(e.name, "Eidolon Beast");
        e.stat = (Stats){500 + day*5,500 + day*5,50 + day/2,28,0.30};
    }
    return e;
}

/* ================= BATTLE ================= */
int calcDamage(Stats a, Stats d) {
    int dmg = a.atk - d.def;
    if (dmg < 1) dmg = 1;
    if ((float)rand() / RAND_MAX < a.crit)
        dmg *= 2;
    return dmg;
}

int battle(Player *p, Enemy e, int day) {
    char msg[100];
    int currentDmg;
    bool playerTurn = true;
    
    int playerBaseX = 10;
    int enemyBaseX = 50;
    int animCounter = 0;
    int currentFrame = 0;
    int cloudFrame = 0;
    
    // Initialize battle screen once
    sprintf(msg, "KAMU BERTEMU %s!", e.name);
    system("cls");
    drawUI(day, p, &e, msg);
    drawBackground(cloudFrame);
    drawGround();
    gotoxy(0, 25);
	printf("[Q] Menyerah");

    
    // Encounter animation - player and enemy appear with slower animation
    for (int i = 0; i < 18; i++) {
        animCounter++;
        if (animCounter >= 3) {
            currentFrame = (currentFrame == 0) ? 1 : 0;
            animCounter = 0;
        }
        
        if (i % 3 == 0) {
            cloudFrame = (cloudFrame == 0) ? 1 : 0;
            drawBackground(cloudFrame);
        }
        
        drawCharacter(playerBaseX, 5, currentFrame, false);
        drawEnemy(enemyBaseX, 5, e.type, false);
        Sleep(100);
    }

    // Battle loop
    while (p->local.hp > 0 && e.stat.hp > 0) {
		
		//SURRENDER CHECK
	    if (checkSurrender()) {
	        gotoxy(0, 23);
    	    printf("Kamu menyerah dari pertarungan...");
    	    Sleep(1500);
    	    return 0; // dianggap kalah
    }
        if (playerTurn) {
            // Player attacks - move forward
            currentDmg = calcDamage(p->local, e.stat);
            e.stat.hp -= currentDmg;
            if (e.stat.hp < 0) e.stat.hp = 0;
            
            sprintf(msg, "Kamu menyerang %s!", e.name);
            gotoxy(0, 23);
            printf("%s", msg);
            for (int i = strlen(msg); i < 80; i++) printf(" ");
            
            // Move player towards enemy
            for (int pos = playerBaseX; pos <= enemyBaseX - 15; pos += 2) {
                animCounter++;
                if (animCounter >= 3) {
                    currentFrame = (currentFrame == 0) ? 1 : 0;
                    animCounter = 0;
                }
                
                clearArea(playerBaseX, 5, 25, 10);
                drawCharacter(pos, 5, currentFrame, false);
                drawEnemy(enemyBaseX, 5, e.type, false);
                Sleep(50);
            }
            
            // Show damage above enemy
            drawDamageNumber(enemyBaseX + 5, 4, currentDmg);
            Sleep(500);
            clearDamageNumber(enemyBaseX + 5, 4);
            
            // Update enemy HP display
            gotoxy(50, 18);
            printf("HP:  %d/%d       ", e.stat.hp, e.stat.maxHP);
            
            // Move player back to original position
            for (int pos = enemyBaseX - 15; pos >= playerBaseX; pos -= 2) {
                animCounter++;
                if (animCounter >= 3) {
                    currentFrame = (currentFrame == 0) ? 1 : 0;
                    animCounter = 0;
                }
                
                clearArea(playerBaseX, 5, 25, 10);
                drawCharacter(pos, 5, currentFrame, false);
                drawEnemy(enemyBaseX, 5, e.type, e.stat.hp <= 0);
                Sleep(50);
            }
            
            if (e.stat.hp <= 0) break;
            playerTurn = false;
            
        } else {
            // Enemy attacks - move forward
            currentDmg = calcDamage(e.stat, p->local);
            p->local.hp -= currentDmg;
            if (p->local.hp < 0) p->local.hp = 0;
            
            sprintf(msg, "%s menyerang kamu!", e.name);
            gotoxy(0, 23);
            printf("%s", msg);
            for (int i = strlen(msg); i < 80; i++) printf(" ");
            
            // Move enemy towards player
            for (int pos = enemyBaseX; pos >= playerBaseX + 20; pos -= 2) {
                clearArea(enemyBaseX - 45, 5, 50, 10);
                drawCharacter(playerBaseX, 5, 0, false);
                drawEnemy(pos, 5, e.type, false);
                Sleep(50);
            }
            
            // Show damage above player
            drawDamageNumber(playerBaseX + 5, 4, currentDmg);
            Sleep(500);
            clearDamageNumber(playerBaseX + 5, 4);
            
            // Update player HP display
            gotoxy(0, 18);
            printf("HP:  %d/%d       ", p->local.hp, p->local.maxHP);
            
            // Move enemy back to original position
            for (int pos = playerBaseX + 20; pos <= enemyBaseX; pos += 2) {
                clearArea(enemyBaseX - 45, 5, 50, 10);
                drawCharacter(playerBaseX, 5, 0, p->local.hp <= 0);
                drawEnemy(pos, 5, e.type, false);
                Sleep(50);
            }
            
            if (p->local.hp <= 0) break;
            playerTurn = true;
        }
        
        // Animate clouds during idle
        cloudFrame = (cloudFrame == 0) ? 1 : 0;
        drawBackground(cloudFrame);
    }
    
    // Result animation
    if (p->local.hp > 0) {
        sprintf(msg, "%s dikalahkan! Kamu menang!", e.name);
        gotoxy(0, 23);
        printf("%s", msg);
        for (int i = strlen(msg); i < 80; i++) printf(" ");
        
        // Victory animation
        for (int i = 0; i < 18; i++) {
            animCounter++;
            if (animCounter >= 3) {
                currentFrame = (currentFrame == 0) ? 1 : 0;
                animCounter = 0;
            }
            
            if (i % 3 == 0) {
                cloudFrame = (cloudFrame == 0) ? 1 : 0;
                drawBackground(cloudFrame);
            }
            
            drawCharacter(playerBaseX, 5, currentFrame, false);
            drawEnemy(enemyBaseX, 5, e.type, true);
            Sleep(100);
        }
        
        int coinReward = (e.type == EASY) ? 50 : (e.type == MINI) ? 150 : (e.type == BOSS) ? 300 : 500;
        coins += coinReward;
        
        gotoxy(0, 25);
        printf("Coins +%d! Total: %d  [ENTER] lanjut...", coinReward, coins);
        savePlayerData(currentUser, p);
        flushInput();
        getchar();
        return 1;
    } else {
        sprintf(msg, "Kamu gugur dalam tugas...");
        gotoxy(0, 23);
        printf("%s", msg);
        for (int i = strlen(msg); i < 80; i++) printf(" ");
        
        // Defeat animation
        for (int i = 0; i < 18; i++) {
            if (i % 3 == 0) {
                cloudFrame = (cloudFrame == 0) ? 1 : 0;
                drawBackground(cloudFrame);
            }
            
            drawCharacter(playerBaseX, 5, 0, true);
            drawEnemy(enemyBaseX, 5, e.type, false);
            Sleep(100);
        }
        
        gotoxy(0, 25);
        printf("[ENTER] lanjut...                                                               ");
        flushInput();
        getchar();
        return 0;
    }
}

/* ================= GAME LOOP ================= */
void PlayGame(Player *p) {
    int battleStreak = 0;
    int battleCount10 = 0;
    int day =0 ;

  	while(1) {
  		if (checkSurrender()) {
        	system("cls");
        	printf("Kamu menyerah di Day %d\n", day);
        	Sleep(1500);
        	break;
    }
  		day++;
        if ((day - 1) % 10 == 0) battleCount10 = 0;

        if (day <= 2) {
        	if (!storyEvent(day, p)) break;
        }
        else if (day % 30 == 0) {
            if (!battle(p, createEnemy(FINAL, day), day)) break;
            battleCount10++;
        }
        else if (day % 10 == 0) {
            if (!battle(p, createEnemy(BOSS, day), day)) break;
            battleCount10++;
            battleStreak = 0;
        }
        else if (day % 5 == 0) {
            if (!battle(p, createEnemy(MINI, day), day)) break;
            battleCount10++;
            battleStreak = 0;
        }
        else {
            if (battleStreak == 2 || battleCount10 >= 4) {
                storyEvent(day, p);
                battleStreak = 0;
            } else {
                int r = rand() % 3;
                if (r == 0) {
                    if (!battle(p, createEnemy(EASY, day), day)) break;
                    battleStreak++;
                    battleCount10++;
                } else if (r == 1) {
                    storyEvent(day, p);
                    battleStreak = 0;
                } else {
                    boostChoice(p, day);
                    battleStreak = 0;
                }
            }
        }
    }

    // Save score to leaderboard
    FILE *fp = fopen(FILE_SCORES, "r");
    ScoreEntry entries[100];
    int count = 0;
    bool userExists = false;
    int userIndex = -1;
    
    if (fp != NULL) {
        while (fscanf(fp, "%s %d", entries[count].username, &entries[count].score) != EOF) {
            if (strcmp(entries[count].username, currentUser) == 0) {
                userExists = true;
                userIndex = count;
            }
            count++;
        }
        fclose(fp);
    }
    
    // Update or add user's score
    if (userExists && userIndex != -1) {
        if (day > entries[userIndex].score) {
            entries[userIndex].score = day;
        }
    } else {
        strcpy(entries[count].username, currentUser);
        entries[count].score = day;
        count++;
    }
    
    // Write back to file
    fp = fopen(FILE_SCORES, "w");
    if (fp != NULL) {
        for (int i = 0; i < count; i++) {
            fprintf(fp, "%s %d\n", entries[i].username, entries[i].score);
        }
        fclose(fp);
    }

    system("cls");
    printf("\nPERJALANAN BERAKHIR.\n");
    printf("\nFinal Score: Day %d reached\n", day);
    system("pause");
}

/* ================= MAIN MENU ================= */
void drawMenu(int startY){
    gotoxy(0, startY);
    printf("===== WELCOME TO GAME =====\n");
    printf("1. Play Game\n");
    printf("2. Inventory\n");
    printf("3. Equip Items\n");
    printf("4. Upgrade Character\n");
    printf("5. Leaderboard\n");
    printf("6. Shop\n");
    printf("7. Choose Character\n");
    printf("0. Logout\n\n");
    printf("What would you like to do [0-7]: ");
}

void MainMenu(Player *p) {
    int frame = 0, frameCounter = 0;
    system("cls");
    while (1) {
        Character c = charList[selectedChar];
        int menuY = c.height + 2;
        frameCounter++;
        if (frameCounter % 12 == 0) {
            frame = (frame == 0) ? 1 : 0;
            drawCharacterStatic(30, 1, frame);
        }
        drawMenu(menuY);
        if (kbhit()){
            char ch = getch();
            if(ch == '0') {
                savePlayerData(currentUser, p);
                return;
            }
            if(ch == '1'){ 
                applyEquipmentStats(p);
                p->local.hp = p->local.maxHP; // Ensure HP is at max before starting
                PlayGame(p);
                system("cls");
            }
            else if(ch == '2'){
                showInventory(); 
                system("cls"); 
            }
            else if(ch == '3'){
                EquipMenu(p);
                system("cls");
            }
            else if(ch == '4'){
                UpgradeMenu(p);
                system("cls");
            }
            else if(ch == '5'){
                showLeaderboard();
                system("cls");
            }
            else if(ch == '6'){
                Shop(p);
                system("cls");
            }
            else if(ch == '7'){
                chooseCharacterMenu(); 
                system("cls"); 
            }
        }
        Sleep(50);
    }
}

/* ================= AUTHENTICATION ================= */
void Register() {
    User newUser;
    FILE *fp;
    bool success = false;
    do {
        system("cls");
        RegisterUI();
        printf("> Username: ");
        scanf("%s", newUser.username);
        if (strcmp(newUser.username, "0") == 0) return;
        if (!isValidComplex(newUser.username)) { printf("[!] Error: Format Username salah!\n"); system("pause"); continue; }
        if (isUsernameTaken(newUser.username)) { printf("[!] Error: Username sudah dipakai!\n"); system("pause"); continue; }
        printf("> Password: ");
        scanf("%s", newUser.password);
        if (!isValidComplex(newUser.password)) { printf("[!] Error: Format Password salah!\n"); system("pause"); continue; }
        fp = fopen(FILE_USERS, "a");
        fprintf(fp, "%s %s\n", newUser.username, newUser.password);
        fclose(fp);
        printf("\n[V] Registrasi BERHASIL!\n");
        success = true;
        system("pause");
    } while (!success);
}

void Login() {
    char inputUser[MAX_LEN], inputPass[MAX_LEN], fileUser[MAX_LEN], filePass[MAX_LEN];
    FILE *fp;
    bool userFound;
    Player p = {
        {120,120,18,10,0.15},
        {120,120,18,10,0.15}
    };
    
    while (1) {
        system("cls");
        LoginUI();
        printf("> Username: ");
        scanf("%s", inputUser);
        if (strcmp(inputUser, "0") == 0) return;
        fp = fopen(FILE_USERS, "r");
        if (fp == NULL) return;
        userFound = false;
        while (fscanf(fp, "%s %s", fileUser, filePass) != EOF) {
            if (strcmp(inputUser, fileUser) == 0) { userFound = true; break; }
        }
        if (!userFound) { fclose(fp); printf("\n[!] Username tidak ditemukan!\n"); system("pause"); continue; }
        while (1) {
            printf("> Password: ");
            scanf("%s", inputPass);
            if (strcmp(inputPass, filePass) == 0) {
                strcpy(currentUser, inputUser);
                init_items();
                loadPlayerData(currentUser, &p);
                fclose(fp);
                printf("\n[V] Login Berhasil!\n");
                system("pause");
                MainMenu(&p);
                return;
            } else printf("\n[!] Password Salah!\n");
        }
    }
}

/* ================= TITLES & MAIN ================= */
void title() {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    const char *asciiArt[] = {
        " ▄████▄   █    ██  ██▀███    ██████ ▓█████ ▓█████▄ ",
        "▒██▀ ▀█   ██  ▓██▒▓██ ▒ ██▒▒██    ▒ ▓█   ▀ ▒██▀ ██▌",
        "▒▓█    ▄ ▓██  ▒██░▓██ ░▄█ ▒░ ▓██▄   ▒███   ░██   █▌",
        "▒▓▓▄ ▄██▒▓▓█  ░██░▒██▀▀█▄     ░▒██  ▒▓█  ▄ ░▓█▄   ▌",
        "▒ ▓███▀ ░▒▒█████▓ ░██▓ ▒██▒▒██████▒▒░▒████▒░▒████▓ ",
        "░ ░▒ ▒  ░░▒▓▒ ▒ ▒ ░ ▒▓ ░▒▓░▒ ▒▓▒ ▒ ░░░ ▒░ ░ ▒▒▓  ▒ ",
        "  ░  ▒   ░░▒░ ░ ░   ░▒ ░ ▒░░ ░▒  ░ ░ ░ ░  ░ ░ ▒  ▒ ",
        "░         ░░░ ░ ░   ░░   ░ ░  ░  ░     ░    ░ ░  ░ ",
        "░ ░         ░        ░           ░     ░  ░   ░    ",
        "░                                           ░      ",
        "  █████▒▒█████   ██▀███  ▓█████   ██████ ▄▄▄█████▓ ",
        "▓██   ▒▒██▒  ██▒▓██ ▒ ██▒▓█   ▀ ▒██    ▒ ▓  ██▒ ▓▒ ",
        "▒████ ░▒██░  ██▒▓██ ░▄█ ▒▒███   ░ ▓██▄   ▒ ▓██░ ▒░ ",
        "░▓█▒  ░▒██   ██░▒██▀▀█▄  ▒▓█  ▄   ▒   ██▒░ ▓██▓ ░  ",
        "░▒█░   ░ ████▓▒░░██▓ ▒██▒░▒████▒▒██████▒▒  ▒██▒ ░  ",
        " ▒ ░   ░ ▒░▒░▒░ ░ ▒▓ ░▒▓░░░ ▒░ ░▒ ▒▓▒ ▒ ░  ▒ ░░    ",
        " ░       ░ ▒ ▒░   ░▒ ░ ▒░ ░ ░  ░░ ░▒  ░ ░    ░     ",
        " ░ ░   ░ ░ ░ ▒    ░░   ░    ░   ░  ░  ░    ░       ",
        "           ░ ░     ░        ░  ░      ░            "
    };

    int lines = sizeof(asciiArt) / sizeof(asciiArt[0]);

    for (int flash = 0; flash < 20; flash++) {
        system("cls");
        if (flash % 2 == 0) {
            for (int i = 0; i < lines; i++) {
                float t = (float)i / (lines - 1);
                int r = (int)(20 + (90 - 20) * t);
                int g = (int)(60 + (55 - 60) * t);
                int b = (int)(20 + (30 - 20) * t);
                
                printf("\033[38;2;%d;%d;%dm%s\033[0m\n", r, g, b, asciiArt[i]);
            }
        }
        Sleep(50);
    }

    system("cls");
    for (int i = 0; i < lines; i++) {
        float t = (float)i / (lines - 1);
        int r = (int)(20 + (90 - 20) * t);
        int g = (int)(60 + (55 - 60) * t);
        int b = (int)(20 + (30 - 20) * t);
        
        printf("\033[38;2;%d;%d;%dm%s\033[0m\n", r, g, b, asciiArt[i]);
    }

    printf("\n"); 
    system("pause");
}

void team() {
    system("cls");
    const char *asciiArt2[] = {
        "                                               	",
        "                              ,--.             	",
        "  .--.--.    .--.--.      ,--/  /|    ,---,.  	 	",
        " /  /    '. /  /    '. ,---,': / '  ,'  .'  \\ 	",
        "|  :  /`. /|  :  /`. / :   : '/ / ,---.' .' | 		",
        ";  |  |--` ;  |  |--`  |   '   ,  |   |  |: |  	",
        "|  :  ;_   |  :  ;_    '   |  /   :   :  :  /  	",
        " \\  \\    `. \\  \\    `. |   ;  ;   :   |    ;   ",
        "  `----.   \\ `----.   \\:   '   \\  |   :     \\  ",
        "  __ \\  \\  | __ \\  \\  ||   |    ' |   |   . |  ",
        " /  /`--'  //  /`--'  /'   : |.  \\'   :  '; |  	",
        "'--'.     /'--'.     / |   | '_\\.'|   |  | ;  	",
        "  `--'---'   `--'---'  '   : |    |   :   /    	",
        "                       ;   |,'    |   | ,'     	",
        "                       '---'      `----'       	",
        "                                               	"
    };
    int lines = sizeof(asciiArt2) / sizeof(asciiArt2[0]);
    for (int i = 0; i < lines; i++) printf("%s\n", asciiArt2[i]);
    sleep(5);
}

int main() {
    srand((unsigned)time(NULL));
    team();
    title();
    while (1) {
        system("cls");
        printf("1. Register\n");
        printf("2. Log In\n");
        printf("0. Exit\n");
        printf("Choose A Number . . . ");
        int choice;
        if (scanf("%d", &choice) != 1) { flushInput(); continue; }
        switch (choice) {
            case 1: 
                Register(); 
                break;
            case 2: 
                Login(); 
                break;
            case 0: 
                return 0;
        }
    }
    return 0;
}