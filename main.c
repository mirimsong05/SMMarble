//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;


typedef struct
{
    char name[MAX_CHARNAME];
    int position;
    int energy;
    int credit;
    int graduated;
} smmPlayer_t;

static smmPlayer_t players[MAX_PLAYER];




//function prototypes
#if 0
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player); //print all the grade history of the player
#endif





int rolldie(int player)
{
    int c;
    int ch;

    (void)player;

    printf("Press Enter to roll a die: ");
    c = getchar();

    // Clear remaining input characters
    if (c != '\n' && c != EOF)
    {
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }
    }

    return rand() % MAX_DIE + 1;
}



//action code when a player stays at a node



void actionNode(int player)
{
    int position;
    int type;
    int credit;
    int energy;

    if (player < 0 || player >= MAX_PLAYER)
        return;

    position = players[player].position;
    type = smmObj_getNodeType(position);

    // Lecture
    if (type == SMMNODE_TYPE_LECTURE)
    {
        credit = smmObj_getNodeCredit(position);
        energy = smmObj_getNodeEnergy(position);

        printf("\n%s arrived at a lecture!\n",
               players[player].name);

        if (players[player].energy >= energy)
        {
            players[player].credit += credit;
            players[player].energy -= energy;

            printf("Credit +%d\n", credit);
            printf("Energy -%d\n", energy);
        }
        else
        {
            printf("Not enough energy to take the lecture!\n");
        }

        if (players[player].credit >= GRADUATE_CREDIT)
        {
            players[player].graduated = 1;
            printf("%s graduated!\n",
                   players[player].name);
        }
    }
    // Restaurant
    else if (type == SMMNODE_TYPE_RESTAURANT)
    {
        energy = smmObj_getNodeEnergy(position);

        players[player].energy += energy;

        printf("\n%s arrived at a restaurant!\n",
               players[player].name);

        printf("Energy +%d\n", energy);
    }
    // Home
    else if (type == SMMNODE_TYPE_HOME)
    {
        energy = smmObj_getNodeEnergy(position);

        players[player].energy += energy;

        printf("\n%s arrived at home!\n",
               players[player].name);

        printf("Energy +%d\n", energy);
    }
}





void generatePlayers(int n, int initEnergy)
{
    int i;

    if (n < 1 || n > MAX_PLAYER)
        return;

    for (i = 0; i < n; i++)
    {
        snprintf(players[i].name, MAX_CHARNAME,
                 "Player%d", i + 1);

        players[i].position = 0;
        players[i].energy = initEnergy;
        players[i].credit = 0;
        players[i].graduated = 0;
    }
}




void printPlayerStatus(int n)
{
    int i;

    printf("\n===== Player Status =====\n");

    for (i = 0; i < n; i++)
    {
        printf("Player %d: %s\n",
               i + 1, players[i].name);

        printf("  Position: %d\n", players[i].position);
        printf("  Energy: %d\n", players[i].energy);
        printf("  Credit: %d\n", players[i].credit);
        printf("  Graduated: %s\n",
               players[i].graduated ? "Yes" : "No");
    }
}




void goForward(int player, int step)
{
    int old_position;

    if (player < 0 || player >= MAX_PLAYER ||
        board_nr <= 0 || step <= 0)
    {
        return;
    }

    old_position = players[player].position;

    players[player].position =
        (players[player].position + step) % board_nr;


    if (old_position + step >= board_nr &&
        players[player].position != 0)
    {
        int home_energy = smmObj_getNodeEnergy(0);

        if (smmObj_getNodeType(0) == SMMNODE_TYPE_HOME &&
            home_energy > 0)
        {
            players[player].energy += home_energy;

            printf("%s passed home! Energy +%d\n",
                   players[player].name, home_energy);
        }
    }


    printf("%s moved %d steps: %d -> %d\n",
           players[player].name,
           step,
           old_position,
           players[player].position);
}



int main(int argc, const char * argv[]) {
    
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    
    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    
    srand(time(NULL));
    
    
    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig 
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }
    
    
    printf("Reading board component......\n");

    
    while (fscanf(fp, "%199s %d %d %d",
                  name, &type, &credit, &energy) == 4)
    {
        if (smmObj_addNode(name, type, credit, energy) != 0)
        {
            printf("Error: Cannot store board node.\n");
            fclose(fp);
            return -1;
        }

        
        printf("%s | Type: %s | Credit: %d | Energy: %d\n",
            name, smmObj_getTypeName(type), credit, energy);
        board_nr++;
    }


fclose(fp);
printf("Total number of board nodes : %i\n", board_nr);

smmObj_printNodes();


printf("\n===== Node Getter Test =====\n");

printf("Node 0 | Type: %d | Credit: %d | Energy: %d\n",
       smmObj_getNodeType(0),
       smmObj_getNodeCredit(0),
       smmObj_getNodeEnergy(0));
    
    
    
    //2. food card config 
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }
    
   
    printf("\n\nReading food card component......\n");

    
    while (fscanf(fp, "%199s %d", name, &energy) == 2)
    {
        if (smmObj_addFood(name, energy) != 0)
        {
            printf("Error: Cannot store food card.\n");
            fclose(fp);
            return -1;
        }

        printf("%s %d\n", name, energy);
        food_nr++;
    }


    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);


    smmObj_printFoods();

    
    
    
    //3. festival card config 
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }
    
   
   
    printf("\n\nReading festival card component......\n");

    
    while (fgets(name, sizeof(name), fp) != NULL)
    {
        name[strcspn(name, "\r\n")] = '\0';

        if (name[0] == '\0')
            continue;

        if (smmObj_addFestival(name) != 0)
        {
            printf("Error: Cannot store festival card.\n");
            fclose(fp);
            return -1;
        }

        printf("%s\n", name);
        festival_nr++;
    }


fclose(fp);
printf("Total number of festival cards : %i\n", festival_nr);

smmObj_printFestivals();


printf("\n===== Grade Name Test =====\n");

printf("Grade 0: %s\n", smmObj_getGradeName(0));
printf("Grade 1: %s\n", smmObj_getGradeName(1));
printf("Grade 3: %s\n", smmObj_getGradeName(3));
printf("Grade 8: %s\n", smmObj_getGradeName(8));

    
    
    
    //2. Player configuration ---------------------------------------------------------------------------------
    
    int player_nr = 0;
    int ch;

    do
    {
        printf("\nEnter number of players (1-%d): ", MAX_PLAYER);

        if (scanf("%d", &player_nr) != 1)
        {
            player_nr = 0;
        }

        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        if (player_nr < 1 || player_nr > MAX_PLAYER)
        {
            printf("Invalid player number. Try again.\n");
        }

    } while (player_nr < 1 || player_nr > MAX_PLAYER);

    printf("Number of players: %d\n", player_nr);
    
    generatePlayers(player_nr, 20);


    printPlayerStatus(player_nr);

    

    
    //3. SM Marble game starts ---------------------------------------------------------------------------------
    
    int turn = 0;

    // Test: each player takes 2 turns
    while (turn < player_nr * 2)
    {
        int current_player = turn % player_nr;
        int dice;

        printf("\n===== Turn %d =====\n", turn + 1);
        printf("%s's turn!\n", players[current_player].name);

        dice = rolldie(current_player);

        printf("Dice result: %d\n", dice);

        goForward(current_player, dice);

        actionNode(current_player);

        printPlayerStatus(player_nr);

        turn++;
    }

    
    return 0;
}
