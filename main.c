/*
 * SMMarble (Week 10-13 integrated version)
 * Reads original course config files; stores objects in linked lists.
 * Compile: gcc -std=c11 -Wall -Wextra main.c smm_object.c smm_database.c -o SMMarble.exe
 */
#include <time.h>
#include <string.h>
#include "smm_common.h"
#include "smm_object.h"
#include "smm_database.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

/* Board special-tile rules are extensions; see README.md. */
typedef struct {
    char name[MAX_CHARNAME];
    int position;
    int energy;
    int credit;
    int graduated;
} smmPlayer_t;

static smmPlayer_t *players = NULL;
static int player_nr = 0;
static int board_nr = 0;
static int food_nr = 0;
static int festival_nr = 0;

static int addObject(int list_nr, int kind, const char *name,
                     int type, int credit, int energy, int grade)
{
    void *obj = smmObj_genObject(kind, name, type, credit, energy, grade);
    if (obj == NULL)
        return -1;
    if (smmdb_addTail(list_nr, obj) != 0) {
        free(obj);
        return -1;
    }
    return 0;
}

static int loadBoard(void)
{
    FILE *fp = fopen(BOARDFILEPATH, "r");
    char name[MAX_CHARNAME];
    int type, credit, energy, read_count;
    if (fp == NULL) {
        printf("[ERROR] Failed to open %s\n", BOARDFILEPATH);
        return -1;
    }
    while ((read_count = fscanf(fp, "%199s %d %d %d", name,
                                &type, &credit, &energy)) == 4) {
        if (type < SMMNODE_TYPE_LECTURE || type > SMMNODE_TYPE_FESTIVAL ||
            addObject(LISTNO_NODE, SMMOBJ_KIND_NODE, name,
                      type, credit, energy, -1) != 0) {
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);
    if (read_count != EOF || smmdb_len(LISTNO_NODE) < 1) {
        printf("[ERROR] Invalid board configuration.\n");
        return -1;
    }
    board_nr = smmdb_len(LISTNO_NODE);
    printf("Total number of board nodes: %d\n", board_nr);
    printf("Linked list board nodes: %d\n", smmdb_len(LISTNO_NODE));
    printf("First linked list node: %s\n",
           smmObj_getObjectName(smmdb_getData(LISTNO_NODE, 0)));
    return 0;
}

static int loadFoodCards(void)
{
    FILE *fp = fopen(FOODFILEPATH, "r");
    char name[MAX_CHARNAME];
    int energy, read_count;
    if (fp == NULL) {
        printf("[ERROR] Failed to open %s\n", FOODFILEPATH);
        return -1;
    }
    while ((read_count = fscanf(fp, "%199s %d", name, &energy)) == 2) {
        if (addObject(LISTNO_FOODCARD, SMMOBJ_KIND_FOODCARD,
                      name, 0, 0, energy, -1) != 0) {
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);
    if (read_count != EOF) {
        printf("[ERROR] Invalid food card configuration.\n");
        return -1;
    }
    food_nr = smmdb_len(LISTNO_FOODCARD);
    printf("Total number of food cards: %d\n", food_nr);
    return 0;
}

static int loadFestivalCards(void)
{
    FILE *fp = fopen(FESTFILEPATH, "r");
    char line[MAX_CHARNAME];
    if (fp == NULL) {
        printf("[ERROR] Failed to open %s\n", FESTFILEPATH);
        return -1;
    }
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t n = strcspn(line, "\r\n");
        line[n] = '\0';
        if (n == 0)
            continue;
        if (addObject(LISTNO_FESTCARD, SMMOBJ_KIND_FESTCARD,
                      line, 0, 0, 0, -1) != 0) {
            fclose(fp);
            return -1;
        }
    }
    if (ferror(fp)) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    festival_nr = smmdb_len(LISTNO_FESTCARD);
    printf("Total number of festival cards: %d\n", festival_nr);
    return 0;
}

static int readPlayerCount(void)
{
    char line[80], extra;
    int count;
    for (;;) {
        printf("Enter the number of players (1-%d): ", MAX_PLAYER);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
            return -1;
        if (sscanf(line, " %d %c", &count, &extra) == 1 &&
            count >= 1 && count <= MAX_PLAYER)
            return count;
        printf("Please enter a number from 1 to %d.\n", MAX_PLAYER);
    }
}

int generatePlayers(int n, int initEnergy)
{
    int i;
    if (n < 1 || n > MAX_PLAYER || players != NULL)
        return -1;
    players = calloc((size_t)n, sizeof(*players));
    if (players == NULL)
        return -1;
    player_nr = n;
    for (i = 0; i < n; ++i) {
        snprintf(players[i].name, sizeof(players[i].name), "Player%d", i + 1);
        players[i].position = 0;
        players[i].energy = initEnergy;
        players[i].credit = 0;
        players[i].graduated = 0;
    }
    return 0;
}

void printPlayerStatus(int n)
{
    int i;
    printf("\n===== Player Status =====\n");
    for (i = 0; i < n; ++i) {
        printf("Player %d: %s\n", i + 1, players[i].name);
        printf("  Position: %d\n", players[i].position);
        printf("  Energy: %d\n", players[i].energy);
        printf("  Credit: %d\n", players[i].credit);
        printf("  Graduated: %s\n", players[i].graduated ? "Yes" : "No");
    }
}

void *findGrade(int player, const char *lectureName)
{
    int i, count;
    if (players == NULL || player < 0 || player >= player_nr ||
        lectureName == NULL)
        return NULL;
    count = smmdb_len(LISTNO_OFFSET_GRADE + player);
    for (i = 0; i < count; ++i) {
        void *obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (obj != NULL && strcmp(smmObj_getObjectName(obj), lectureName) == 0)
            return obj;
    }
    return NULL;
}

void printGrades(int player)
{
    int i, count;
    if (players == NULL || player < 0 || player >= player_nr)
        return;
    count = smmdb_len(LISTNO_OFFSET_GRADE + player);
    printf("\n===== %s Grade History =====\n", players[player].name);
    if (count == 0) {
        printf("No grade records yet.\n");
        return;
    }
    for (i = 0; i < count; ++i) {
        void *obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (obj != NULL) {
            printf("%d. %s | Credit: %d | Grade: %s\n",
                   i + 1, smmObj_getObjectName(obj),
                   smmObj_getObjectCredit(obj),
                   smmObj_getGradeName(smmObj_getObjectGrade(obj)));
        }
    }
}

int rolldie(int player)
{
    char line[80];
    for (;;) {
        printf("Press Enter to roll a die (g to see grade): ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
            return 0; /* user ended input */
        if (line[0] == 'g' || line[0] == 'G') {
            printGrades(player);
            continue; /* displaying grades does not consume the turn */
        }
        if (line[0] == '\n' || line[0] == '\r')
            return rand() % MAX_DIE + 1;
        printf("Enter: roll, g: grade history.\n");
    }
}

void goForward(int player, int step)
{
    int old_position, new_position;
    void *home;
    if (players == NULL || player < 0 || player >= player_nr ||
        board_nr <= 0 || step <= 0)
        return;

    old_position = players[player].position;
    new_position = (old_position + step) % board_nr;
    players[player].position = new_position;

    if (old_position + step >= board_nr && new_position != 0) {
        home = smmdb_getData(LISTNO_NODE, 0);
        if (home != NULL && smmObj_getObjectType(home) == SMMNODE_TYPE_HOME) {
            int bonus = smmObj_getObjectEnergy(home);
            if (bonus > 0) {
                players[player].energy += bonus;
                printf("%s passed home! Energy +%d\n",
                       players[player].name, bonus);
            }
        }
    }
    printf("%s moved %d steps: %d -> %d\n",
           players[player].name, step, old_position, new_position);
}

static void applyEnergy(int player, int amount)
{
    int old_energy = players[player].energy;
    players[player].energy += amount;
    if (players[player].energy < 0)
        players[player].energy = 0;
    printf("Energy %+d (now %d)\n",
           players[player].energy - old_energy,
           players[player].energy);
}

void actionNode(int player)
{
    void *node;
    int type, energy, credit, pos;
    if (players == NULL || player < 0 || player >= player_nr)
        return;
    pos = players[player].position;
    node = smmdb_getData(LISTNO_NODE, pos);
    if (node == NULL)
        return;
    type = smmObj_getObjectType(node);
    credit = smmObj_getObjectCredit(node);
    energy = smmObj_getObjectEnergy(node);

    switch (type) {
    case SMMNODE_TYPE_LECTURE: {
        int grade;
        void *gradeObj;
        printf("%s arrived at a lecture! (%s)\n",
               players[player].name, smmObj_getObjectName(node));
        if (findGrade(player, smmObj_getObjectName(node)) != NULL) {
            printf("%s already completed this lecture!\n",
                   players[player].name);
            break;
        }
        if (players[player].energy < energy) {
            printf("Not enough energy! Need %d, have %d.\n",
                   energy, players[player].energy);
            break;
        }
        grade = rand() % 9;
        gradeObj = smmObj_genObject(SMMOBJ_KIND_GRADE,
                     smmObj_getObjectName(node), type, credit, 0, grade);
        if (gradeObj == NULL) {
            printf("[ERROR] Failed to allocate grade record.\n");
            break;
        }
        if (smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradeObj) != 0) {
            free(gradeObj);
            printf("[ERROR] Failed to save grade record.\n");
            break;
        }
        players[player].credit += credit;
        players[player].energy -= energy;
        printf("Credit +%d\nEnergy -%d\nGrade: %s\n", credit, energy,
               smmObj_getGradeName(grade));
        printf("Saved grade records: %d\n",
               smmdb_len(LISTNO_OFFSET_GRADE + player));
        if (players[player].credit >= GRADUATE_CREDIT) {
            players[player].graduated = 1;
            printf("%s graduated!\n", players[player].name);
        }
        break;
    }
    case SMMNODE_TYPE_RESTAURANT:
        printf("%s arrived at a restaurant! (%s)\n",
               players[player].name, smmObj_getObjectName(node));
        applyEnergy(player, energy);
        break;
    case SMMNODE_TYPE_HOME:
        printf("%s arrived home!\n", players[player].name);
        applyEnergy(player, energy);
        break;
    case SMMNODE_TYPE_LABORATORY:
        printf("%s arrived at the laboratory!\n", players[player].name);
        if (players[player].energy >= energy)
            applyEnergy(player, -energy);
        else
            printf("Not enough energy for the lab (%d needed).\n", energy);
        break;
    case SMMNODE_TYPE_GOTOLAB: {
        int i, lab_index = -1;
        for (i = 0; i < board_nr; ++i) {
            void *other = smmdb_getData(LISTNO_NODE, i);
            if (other != NULL && smmObj_getObjectType(other) == SMMNODE_TYPE_LABORATORY) {
                lab_index = i;
                break;
            }
        }
        if (lab_index < 0) {
            printf("No laboratory tile found.\n");
            break;
        }
        printf("Experiment time! Move to laboratory (%d).\n", lab_index);
        players[player].position = lab_index;
        /* Treat a teleport as a direct move, without a home-passing bonus. */
        {
            void *lab = smmdb_getData(LISTNO_NODE, lab_index);
            int lab_energy = smmObj_getObjectEnergy(lab);
            if (players[player].energy >= lab_energy)
                applyEnergy(player, -lab_energy);
            else
                printf("Not enough energy for the lab (%d needed).\n", lab_energy);
        }
        break;
    }
    case SMMNODE_TYPE_FOODCHANCE:
        if (food_nr > 0) {
            void *food = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            printf("Food chance: %s\n", smmObj_getObjectName(food));
            applyEnergy(player, smmObj_getObjectEnergy(food));
        } else {
            printf("No food cards available.\n");
        }
        break;
    case SMMNODE_TYPE_FESTIVAL:
        if (festival_nr > 0) {
            void *fest = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("Festival: %s\n", smmObj_getObjectName(fest));
        } else {
            printf("No festival cards available.\n");
        }
        break;
    default:
        printf("Unknown tile type: %d\n", type);
        break;
    }
}

int main(void)
{
    int count, turn = 0, winner = -1, stopped = 0;
    srand((unsigned int)time(NULL));
    printf("===== SM Marble =====\n");

    if (loadBoard() != 0 || loadFoodCards() != 0 ||
        loadFestivalCards() != 0) {
        stopped = 1;
        goto cleanup;
    }

    count = readPlayerCount();
    if (count < 0 || generatePlayers(count, 20) != 0) {
        printf("[ERROR] Failed to create players.\n");
        stopped = 1;
        goto cleanup;
    }
    printPlayerStatus(player_nr);

    while (winner < 0) {
        int current_player = turn % player_nr;
        int dice;
        printf("\n===== Turn %d =====\n", turn + 1);
        printf("%s's turn!\n", players[current_player].name);
        dice = rolldie(current_player);
        if (dice == 0) {
            printf("Input ended; game stopped.\n");
            stopped = 1;
            break;
        }
        printf("Dice result: %d\n", dice);
        goForward(current_player, dice);
        actionNode(current_player);
        printPlayerStatus(player_nr);

        if (players[current_player].graduated) {
            winner = current_player;
            printf("\n===== GAME OVER =====\n");
            printf("Winner: %s!\n", players[winner].name);
            printf("Total Credits: %d\n", players[winner].credit);
            break;
        }
        ++turn;
    }

    if (winner >= 0) {
        printf("\n===== Winner's Grade History =====\n");
        printGrades(winner);
    }
    printf("\n===== Final Grade History =====\n");
    for (int i = 0; i < player_nr; ++i)
        printGrades(i);

cleanup:
    free(players);
    players = NULL;
    smmdb_clearAll();
    return stopped ? EXIT_FAILURE : EXIT_SUCCESS;
}
