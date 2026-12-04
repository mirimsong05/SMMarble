/*
 * SMMarble: implementation based on the 2026 project problem definition.
 * Compile with: gcc -std=c11 -Wall -Wextra main.c smm_object.c smm_database.c -o SMMarble.exe
 * The originally provided smm_database.c/.h are used without modification.
 */
#include <string.h>
#include <time.h>
#include "smm_common.h"
#include "smm_object.h"
#include "smm_database.h"


/*
 * Windows console UTF-8 output:
 * - Win32 console: decode our UTF-8 text and write UTF-16 with WriteConsoleW.
 * - Redirected stdout (including `| cat`): preserve original UTF-8 bytes.
 * This avoids depending on the console's legacy ANSI/code-page conversions.
 */
#ifdef _WIN32
#include <windows.h>
#include <stdarg.h>

static int smmPrintfUtf8(const char *format, ...)
{
    va_list args, length_args;
    int count;
    char *utf8;
    HANDLE console;
    DWORD mode;

    va_start(args, format);
    va_copy(length_args, args);
    count = vsnprintf(NULL, 0, format, length_args);
    va_end(length_args);
    if (count < 0) {
        va_end(args);
        return -1;
    }
    utf8 = malloc((size_t)count + 1);
    if (utf8 == NULL) {
        va_end(args);
        return -1;
    }
    vsnprintf(utf8, (size_t)count + 1, format, args);
    va_end(args);

    console = GetStdHandle(STD_OUTPUT_HANDLE);
    if (console != NULL && console != INVALID_HANDLE_VALUE &&
        GetConsoleMode(console, &mode)) {
        int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                         utf8, count, NULL, 0);
        if (length > 0) {
            wchar_t *wide = malloc((size_t)length * sizeof(*wide));
            if (wide != NULL) {
                DWORD written = 0;
                BOOL converted = MultiByteToWideChar(
                    CP_UTF8, MB_ERR_INVALID_CHARS, utf8, count, wide,
                    length) == length;
                BOOL output_ok = converted &&
                    WriteConsoleW(console, wide, (DWORD)length,
                                  &written, NULL);
                free(wide);
                if (output_ok) {
                    free(utf8);
                    return count;
                }
            }
        }
    }
    /* When piping or redirecting, send raw UTF-8 without transcoding. */
    if (fwrite(utf8, 1, (size_t)count, stdout) != (size_t)count) {
        free(utf8);
        return -1;
    }
    free(utf8);
    return count;
}
#define printf smmPrintfUtf8
#endif

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH  "marbleFoodConfig.txt"
#define FESTFILEPATH  "marbleFestivalConfig.txt"

typedef struct {
    char name[MAX_CHARNAME];
    int position;
    int energy;
    int credit;
    int graduated;
    int experimenting;
    int experiment_target;
} smmPlayer_t;

static smmPlayer_t *players = NULL;
static int player_nr = 0;
static int board_nr = 0;
static int food_nr = 0;
static int festival_nr = 0;
static int laboratory_pos = -1;

/* Returns 1 for a complete input line, 0 for EOF, -1 for a long line. */
static int readLine(char *buffer, size_t size)
{
    size_t n;
    int c;
    if (fgets(buffer, (int)size, stdin) == NULL)
        return 0;
    n = strcspn(buffer, "\r\n");
    if (buffer[n] != '\0') {
        buffer[n] = '\0';
        return 1;
    }
    if (feof(stdin))
        return 1;
    /* If this is an exactly-sized line terminated at EOF, accept it. */
    c = getchar();
    if (c == '\n' || c == '\r' || c == EOF)
        return 1;
    while (c != '\n' && c != EOF)
        c = getchar();
    return -1;
}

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
    char line[512], name[MAX_CHARNAME], trailing;
    int type, credit, energy, have_experiment = 0;
    if (fp == NULL) {
        printf("[ERROR] Cannot open %s.\n", BOARDFILEPATH);
        return -1;
    }
    while (fgets(line, sizeof line, fp) != NULL) {
        size_t p = strspn(line, " \t\r\n");
        if (line[p] == '\0' || line[p] == '#')
            continue;
        if (strchr(line, '\n') == NULL && !feof(fp)) {
            printf("[ERROR] Board configuration line is too long.\n");
            fclose(fp);
            return -1;
        }
        if (sscanf(line, " %199s %d %d %d %c", name, &type,
                   &credit, &energy, &trailing) != 4 ||
            type < SMMNODE_TYPE_LECTURE || type > SMMNODE_TYPE_FESTIVAL) {
            printf("[ERROR] Invalid board configuration line: %s\n", line);
            fclose(fp);
            return -1;
        }
        if (board_nr == 0 && type != SMMNODE_TYPE_HOME) {
            printf("[ERROR] The first board node must be Home (type 3).\n");
            fclose(fp);
            return -1;
        }
        if (type == SMMNODE_TYPE_LABORATORY && laboratory_pos < 0)
            laboratory_pos = board_nr;
        if (type == SMMNODE_TYPE_GOTOLAB)
            have_experiment = 1;
        if (addObject(LISTNO_NODE, SMMOBJ_KIND_NODE, name,
                      type, credit, energy, -1) != 0) {
            printf("[ERROR] Cannot allocate board node.\n");
            fclose(fp);
            return -1;
        }
        ++board_nr;
    }
    if (ferror(fp)) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    if (board_nr < 1 || (have_experiment && laboratory_pos < 0)) {
        printf("[ERROR] Board is empty or an Experiment node has no Laboratory.\n");
        return -1;
    }
    printf("Loaded %d board nodes.\n", board_nr);
    return 0;
}

static int loadFoodCards(void)
{
    FILE *fp = fopen(FOODFILEPATH, "r");
    char line[512], name[MAX_CHARNAME], trailing;
    int energy;
    if (fp == NULL) {
        printf("[ERROR] Cannot open %s.\n", FOODFILEPATH);
        return -1;
    }
    while (fgets(line, sizeof line, fp) != NULL) {
        size_t p = strspn(line, " \t\r\n");
        if (line[p] == '\0' || line[p] == '#')
            continue;
        if (sscanf(line, " %199s %d %c", name, &energy, &trailing) != 2 ||
            addObject(LISTNO_FOODCARD, SMMOBJ_KIND_FOODCARD,
                      name, 0, 0, energy, -1) != 0) {
            printf("[ERROR] Invalid food card line: %s\n", line);
            fclose(fp);
            return -1;
        }
        ++food_nr;
    }
    if (ferror(fp)) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    printf("Loaded %d food cards.\n", food_nr);
    return 0;
}

static int loadFestivalCards(void)
{
    FILE *fp = fopen(FESTFILEPATH, "r");
    char line[MAX_CHARNAME];
    if (fp == NULL) {
        printf("[ERROR] Cannot open %s.\n", FESTFILEPATH);
        return -1;
    }
    while (fgets(line, sizeof line, fp) != NULL) {
        size_t n = strcspn(line, "\r\n");
        line[n] = '\0';
        if (n == 0)
            continue;
        if (n == sizeof line - 1 && !feof(fp)) {
            printf("[ERROR] Festival mission is too long.\n");
            fclose(fp);
            return -1;
        }
        if (addObject(LISTNO_FESTCARD, SMMOBJ_KIND_FESTCARD,
                      line, 0, 0, 0, -1) != 0) {
            printf("[ERROR] Cannot allocate festival card.\n");
            fclose(fp);
            return -1;
        }
        ++festival_nr;
    }
    if (ferror(fp)) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    printf("Loaded %d festival cards.\n", festival_nr);
    return 0;
}

static int readPlayerCount(void)
{
    char line[80], extra;
    int count;
    for (;;) {
        printf("Enter the number of players (1-%d): ", MAX_PLAYER);
        fflush(stdout);
        if (readLine(line, sizeof line) != 1)
            return -1;
        if (sscanf(line, " %d %c", &count, &extra) == 1 &&
            count >= 1 && count <= MAX_PLAYER)
            return count;
        printf("Please enter a number between 1 and %d.\n", MAX_PLAYER);
    }
}

static int generatePlayers(int n, int home_energy)
{
    int i;
    char line[MAX_CHARNAME];
    if (n < 1 || n > MAX_PLAYER || players != NULL)
        return -1;
    players = calloc((size_t)n, sizeof *players);
    if (players == NULL)
        return -1;
    player_nr = n;
    for (i = 0; i < n; ++i) {
        for (;;) {
            printf("Enter name for player %d: ", i + 1);
            fflush(stdout);
            if (readLine(line, sizeof line) != 1)
                return -1;
            if (strspn(line, " \t") == strlen(line)) {
                printf("Player name cannot be blank.\n");
                continue;
            }
            strcpy(players[i].name, line);
            break;
        }
        players[i].position = 0;
        players[i].energy = home_energy;
        players[i].credit = 0;
        players[i].graduated = 0;
        players[i].experimenting = 0;
        players[i].experiment_target = 0;
    }
    return 0;
}

static void printPlayerStatus(void)
{
    int i;
    printf("\n===== Player Status =====\n");
    for (i = 0; i < player_nr; ++i) {
        const void *tile = smmdb_getData(LISTNO_NODE, players[i].position);
        printf("Player %d: %s\n", i + 1, players[i].name);
        printf("  Position: %d (%s)\n", players[i].position,
               smmObj_getObjectName(tile));
        printf("  Experimenting: %s", players[i].experimenting ? "Yes" : "No");
        if (players[i].experimenting)
            printf(" (success if die >= %d)", players[i].experiment_target);
        printf("\n  Credit: %d\n  Energy: %d\n",
               players[i].credit, players[i].energy);
    }
}

static void *findGrade(int player, const char *lecture_name)
{
    int i;
    int count = smmdb_len(LISTNO_OFFSET_GRADE + player);
    for (i = 0; i < count; ++i) {
        void *obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (obj != NULL && strcmp(smmObj_getObjectName(obj), lecture_name) == 0)
            return obj;
    }
    return NULL;
}

static void printGrades(int player)
{
    int i;
    int count = smmdb_len(LISTNO_OFFSET_GRADE + player);
    printf("\n===== %s Grade History =====\n", players[player].name);
    if (count == 0) {
        printf("No grades recorded.\n");
        return;
    }
    for (i = 0; i < count; ++i) {
        void *obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("%d. %s | Credit: %d | Grade: %s\n",
               i + 1, smmObj_getObjectName(obj),
               smmObj_getObjectCredit(obj),
               smmObj_getGradeName(smmObj_getObjectGrade(obj)));
    }
}

/* Returns 0 on EOF; positive 1..MAX_DIE for the rolled value. */
static int rolldie(int player)
{
    char line[80];
    for (;;) {
        printf("Press Enter to roll (g to see grades): ");
        fflush(stdout);
        if (readLine(line, sizeof line) != 1)
            return 0;
        if ((line[0] == 'g' || line[0] == 'G') && line[1] == '\0') {
            printGrades(player);
            continue;
        }
        if (line[0] == '\0')
            return rand() % MAX_DIE + 1;
        printf("Enter only: roll; g: grades.\n");
    }
}

/* Adds exactly one Home energy bonus for each passage across node 0. */
static void goForward(int player, int steps)
{
    int i;
    int from = players[player].position;
    void *home = smmdb_getData(LISTNO_NODE, 0);
    int home_bonus = smmObj_getObjectEnergy(home);
    printf("%s moves %d steps from %s:\n", players[player].name, steps,
           smmObj_getObjectName(smmdb_getData(LISTNO_NODE, from)));
    for (i = 0; i < steps; ++i) {
        const void *tile;
        players[player].position = (players[player].position + 1) % board_nr;
        tile = smmdb_getData(LISTNO_NODE, players[player].position);
        printf("  Step %d: %s\n", i + 1, smmObj_getObjectName(tile));
        if (players[player].position == 0) {
            players[player].energy += home_bonus;
            printf("  Passed Home! Energy %+d (now %d)\n",
                   home_bonus, players[player].energy);
        }
    }
    /* Completing enough credits only qualifies the player to graduate.
       The game ends when the player actually reaches Home (position 0). */
    if (players[player].position == 0 && players[player].credit >= GRADUATE_CREDIT)
        players[player].graduated = 1;
}

/* Returns 1 for 'take', 0 for 'drop', -1 on ended input. */
static int askTakeLecture(void)
{
    char line[80];
    for (;;) {
        printf("Take this lecture or drop it? (t/d): ");
        fflush(stdout);
        if (readLine(line, sizeof line) != 1)
            return -1;
        if ((line[0] == 't' || line[0] == 'T') && line[1] == '\0')
            return 1;
        if ((line[0] == 'd' || line[0] == 'D') && line[1] == '\0')
            return 0;
        printf("Please enter t or d.\n");
    }
}

/* Returns -1 on ended input, 0 otherwise. */
static int actionNode(int player)
{
    smmPlayer_t *p = &players[player];
    void *tile = smmdb_getData(LISTNO_NODE, p->position);
    int type = smmObj_getObjectType(tile);
    int energy = smmObj_getObjectEnergy(tile);
    int credit = smmObj_getObjectCredit(tile);
    switch (type) {
        case SMMNODE_TYPE_LECTURE: {
            int choice, grade;
            const char *lecture = smmObj_getObjectName(tile);
            printf("Arrived at lecture: %s (credit %d, energy required %d)\n",
                   lecture, credit, energy);
            if (findGrade(player, lecture) != NULL) {
                printf("Already completed: %s. No additional credit.\n", lecture);
                break;
            }
            if (p->energy < energy) {
                printf("Not enough energy for %s. Lecture skipped.\n", lecture);
                break;
            }
            choice = askTakeLecture();
            if (choice < 0)
                return -1;
            if (choice == 0) {
                printf("Lecture dropped: %s.\n", lecture);
                break;
            }
            grade = rand() % 9;
            if (addObject(LISTNO_OFFSET_GRADE + player, SMMOBJ_KIND_GRADE,
                          lecture, SMMNODE_TYPE_LECTURE, credit, 0, grade) != 0) {
                printf("[ERROR] Failed to record grade.\n");
                return -1;
            }
            p->energy -= energy;
            p->credit += credit;
            printf("Lecture completed: %s | Credit +%d | Energy -%d | Grade %s\n",
                   lecture, credit, energy, smmObj_getGradeName(grade));
            if (p->credit >= GRADUATE_CREDIT)
                printf("%s has enough credits. Return to Home to graduate!\n", p->name);
            break;
        }
        case SMMNODE_TYPE_RESTAURANT:
            p->energy += energy;
            printf("Restaurant %s: Energy %+d (now %d)\n",
                   smmObj_getObjectName(tile), energy, p->energy);
            break;
        case SMMNODE_TYPE_LABORATORY:
            /* Arriving normally is NOT the same as entering an experiment. */
            printf("At Laboratory %s (not automatically experimenting).\n",
                   smmObj_getObjectName(tile));
            break;
        case SMMNODE_TYPE_HOME:
            /* Energy was already granted on the exact step into Home. */
            printf("At Home: %s.\n", smmObj_getObjectName(tile));
            break;
        case SMMNODE_TYPE_GOTOLAB: {
            void *laboratory = smmdb_getData(LISTNO_NODE, laboratory_pos);
            p->experimenting = 1;
            p->experiment_target = rand() % MAX_DIE + 1;
            p->position = laboratory_pos;
            printf("Experiment started! Teleport to Laboratory: %s\n",
                   smmObj_getObjectName(laboratory));
            printf("Experiment success requires die >= %d.\n",
                   p->experiment_target);
            break;
        }
        case SMMNODE_TYPE_FOODCHANCE: {
            void *card;
            if (food_nr <= 0) {
                printf("No food cards configured.\n");
                break;
            }
            card = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            p->energy += smmObj_getObjectEnergy(card);
            printf("Food card %s: Energy %+d (now %d)\n",
                   smmObj_getObjectName(card), smmObj_getObjectEnergy(card),
                   p->energy);
            break;
        }
        case SMMNODE_TYPE_FESTIVAL: {
            void *card;
            char line[80];
            if (festival_nr <= 0) {
                printf("No festival missions configured.\n");
                break;
            }
            card = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("Festival mission: %s\n", smmObj_getObjectName(card));
            printf("Complete the mission, then press Enter: ");
            fflush(stdout);
            if (readLine(line, sizeof line) != 1)
                return -1;
            printf("Mission acknowledged.\n");
            break;
        }
        default:
            printf("[ERROR] Unknown node type %d.\n", type);
            return -1;
    }
    return 0;
}

/* The provided database implementation is intentionally unmodified.
 * Its cached pointer is reset to the head before deleting each TAIL node,
 * avoiding its documented stale-cache/head-deletion edge case.
 */
static void cleanupDatabase(void)
{
    int list;
    for (list = 0; list < LISTNO_OFFSET_GRADE + MAX_PLAYER; ++list) {
        while (smmdb_len(list) > 0) {
            int tail = smmdb_len(list) - 1;
            (void)smmdb_getData(list, 0); /* reset original database cache */
            if (smmdb_deleteData(list, tail) != 0)
                break;
        }
    }
}

int main(void)
{
    int count;
    int turn = 0;
    int winner = -1;
    int stopped = 0;
    void *home;

#ifdef _WIN32
    /* Allow UTF-8 player names in the interactive Windows console. */
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    srand((unsigned int)time(NULL));
    if (loadBoard() != 0 || loadFoodCards() != 0 || loadFestivalCards() != 0) {
        stopped = 1;
        goto cleanup;
    }
    home = smmdb_getData(LISTNO_NODE, 0);
    count = readPlayerCount();
    if (count < 0 || generatePlayers(count, smmObj_getObjectEnergy(home)) != 0) {
        printf("[ERROR] Could not initialize players.\n");
        stopped = 1;
        goto cleanup;
    }

    while (winner < 0) {
        int current_player = turn % player_nr;
        int die;
        smmPlayer_t *p = &players[current_player];
        printf("\n===== Turn %d: %s =====\n", turn + 1, p->name);
        printPlayerStatus(); /* required at the START of every turn */
        die = rolldie(current_player);
        if (die == 0) {
            printf("Input ended; stopping game.\n");
            stopped = 1;
            break;
        }
        printf("Dice result: %d\n", die);

        if (p->experimenting) {
            void *lab = smmdb_getData(LISTNO_NODE, p->position);
            int cost = smmObj_getObjectEnergy(lab);
            p->energy -= cost; /* negative values are explicitly allowed */
            printf("Experiment attempt at %s: Energy -%d (now %d).\n",
                   smmObj_getObjectName(lab), cost, p->energy);
            if (die < p->experiment_target) {
                printf("Experiment failed (rolled %d, need %d). Stay in Laboratory.\n",
                       die, p->experiment_target);
                ++turn;
                continue;
            }
            printf("Experiment success! Rolled %d (need %d).\n",
                   die, p->experiment_target);
            p->experimenting = 0;
            p->experiment_target = 0;
            /* Unlike failure, success allows movement on this turn. */
        }

        goForward(current_player, die);
        if (p->graduated) {
            winner = current_player;
            break; /* game ends immediately on arrival at Home */
        }
        if (actionNode(current_player) != 0) {
            printf("Input ended; stopping game.\n");
            stopped = 1;
            break;
        }
        ++turn;
    }

    if (winner >= 0) {
        printf("\n===== GAME OVER =====\n");
        printf("Winner: %s!\nTotal Credits: %d\n",
               players[winner].name, players[winner].credit);
        printGrades(winner); /* winner's course/credit/grade list exactly once */
    }

cleanup:
    free(players);
    players = NULL;
    cleanupDatabase();
    return stopped ? EXIT_FAILURE : EXIT_SUCCESS;
}
