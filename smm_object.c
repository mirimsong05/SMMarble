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

#define MAX_NODE 100

static char board_name[MAX_NODE][MAX_CHARNAME];
static int board_type[MAX_NODE];
static int board_credit[MAX_NODE];
static int board_energy[MAX_NODE];
static int board_count = 0;

int smmObj_addNode(const char *name, int type, int credit, int energy)
{
    int i;

    if (name == NULL || board_count >= MAX_NODE)
        return -1;

    i = board_count;

    strncpy(board_name[i], name, MAX_CHARNAME - 1);
    board_name[i][MAX_CHARNAME - 1] = '\0';

    board_type[i] = type;
    board_credit[i] = credit;
    board_energy[i] = energy;

    board_count++;

    return 0;
}


void smmObj_printNodes(void)
{
    int i;

    printf("\n===== Stored Board Nodes =====\n");

    for (i = 0; i < board_count; i++)
    {
        printf("[%d] %s | Type: %d | Credit: %d | Energy: %d\n",
               i + 1,
               board_name[i],
               board_type[i],
               board_credit[i],
               board_energy[i]);
    }

    printf("Stored nodes: %d\n", board_count);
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

