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


static char player_name[MAX_PLAYER][MAX_CHARNAME];
static int player_position[MAX_PLAYER];
static int player_energy[MAX_PLAYER];
static int player_credit[MAX_PLAYER];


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
    // 10주차 파일 입출력 테스트 중
    // 게임 동작은 이후 실습에서 구현
    (void)player;
}


void generatePlayers(int n, int initEnergy)
{
    int i;

    if (n < 1 || n > MAX_PLAYER)
        return;

    for (i = 0; i < n; i++)
    {
        snprintf(player_name[i], MAX_CHARNAME,
                 "Player%d", i + 1);

        player_position[i] = 0;
        player_energy[i] = initEnergy;
        player_credit[i] = 0;
    }
}


void printPlayerStatus(int n)
{
    int i;

    printf("\n===== Player Status =====\n");

    for (i = 0; i < n; i++)
    {
        printf("Player %d: %s\n", i + 1, player_name[i]);
        printf("  Position: %d\n", player_position[i]);
        printf("  Energy: %d\n", player_energy[i]);
        printf("  Credit: %d\n", player_credit[i]);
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

    old_position = player_position[player];

    player_position[player] =
        (player_position[player] + step) % board_nr;

    printf("%s moved %d steps: %d -> %d\n",
           player_name[player],
           step,
           old_position,
           player_position[player]);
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

    
    int die_result = rolldie(0);

    printf("Dice result: %d\n", die_result);

    goForward(0, die_result);

    printPlayerStatus(player_nr);

    
    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (0) //is anybody graduated?
    {
        int die_result;
        
        //4-1. initial printing
        //printPlayerStatus();
        
        //4-2. die rolling (if not in experiment)
        
        
        //4-3. go forward
        //goForward();

		//4-4. take action at the destination node of the board
        //actionNode();
        
        //4-5. next turn
        
    }
    
    return 0;
}
