//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <stdio.h>
#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9

typedef struct
{
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
} smmObject_t;


static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};

const char* smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
    {
        return "unknown";
    }

    return smmGradeName[grade];
}



const char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
    {
        return "unknown";
    }

    return smmNodeName[type];
}


#define MAX_NODE 100

static smmObject_t boardnode[MAX_NODE];
static int board_count = 0;


int smmObj_addNode(const char *name, int type, int credit, int energy)
{
    int i;

    if (name == NULL || board_count >= MAX_NODE)
        return -1;

    i = board_count;

    strncpy(boardnode[i].name, name, MAX_CHARNAME - 1);
    boardnode[i].name[MAX_CHARNAME - 1] = '\0';

    boardnode[i].type = type;
    boardnode[i].credit = credit;
    boardnode[i].energy = energy;

    board_count++;

    return 0;
}



void smmObj_printNodes(void)
{
    int i;

    printf("\n===== Stored Board Nodes =====\n");

    for (i = 0; i < board_count; i++)
    {
        printf("[%d] %s | Type: %s | Credit: %d | Energy: %d\n",
               i + 1,
               boardnode[i].name,
               smmObj_getTypeName(boardnode[i].type),
               boardnode[i].credit,
               boardnode[i].energy);
    }

    printf("Stored nodes: %d\n", board_count);
}

int smmObj_getNodeType(int index)
{
    if (index < 0 || index >= board_count)
        return -1;

    return boardnode[index].type;
}

int smmObj_getNodeCredit(int index)
{
    if (index < 0 || index >= board_count)
        return -1;

    return boardnode[index].credit;
}

int smmObj_getNodeEnergy(int index)
{
    if (index < 0 || index >= board_count)
        return -1;

    return boardnode[index].energy;
}


#define MAX_FOOD 100

static char food_name[MAX_FOOD][MAX_CHARNAME];
static int food_energy[MAX_FOOD];
static int food_count = 0;

// Store food card information
int smmObj_addFood(const char *name, int energy)
{
    int i;

    if (name == NULL || food_count >= MAX_FOOD)
        return -1;

    i = food_count;

    strncpy(food_name[i], name, MAX_CHARNAME - 1);
    food_name[i][MAX_CHARNAME - 1] = '\0';

    food_energy[i] = energy;

    food_count++;

    return 0;
}


void smmObj_printFoods(void)
{
    int i;

    printf("\n===== Stored Food Cards =====\n");

    for (i = 0; i < food_count; i++)
    {
        printf("[%d] %s | Energy: %d\n",
               i + 1,
               food_name[i],
               food_energy[i]);
    }

    printf("Stored food cards: %d\n", food_count);
}


#define MAX_FESTIVAL 100

static char festival_name[MAX_FESTIVAL][MAX_CHARNAME];
static int festival_count = 0;

// Store festival card information
int smmObj_addFestival(const char *name)
{
    int i;

    if (name == NULL || festival_count >= MAX_FESTIVAL)
        return -1;

    i = festival_count;

    strncpy(festival_name[i], name, MAX_CHARNAME - 1);
    festival_name[i][MAX_CHARNAME - 1] = '\0';

    festival_count++;

    return 0;
}

void smmObj_printFestivals(void)
{
    int i;

    printf("\n===== Stored Festival Cards =====\n");

    for (i = 0; i < festival_count; i++)
    {
        printf("[%d] %s\n",
               i + 1,
               festival_name[i]);
    }

    printf("Stored festival cards: %d\n", festival_count);
}


//object generation
void smmObj_genNode(void)
{
    
}



//member retrieving




#if 0
//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    return smmGradeName[grade];
}
#endif

