//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/



//object generation

void smmObj_genNode(void);


//member retrieving


//element to string



int smmObj_addNode(const char *name, int type, int credit, int energy);
void smmObj_printNodes(void);

int smmObj_addFood(const char *name, int energy);
void smmObj_printFoods(void);

int smmObj_addFestival(const char *name);
void smmObj_printFestivals(void);


#define SMMNODE_TYPE_LECTURE       0
#define SMMNODE_TYPE_RESTAURANT    1
#define SMMNODE_TYPE_LABORATORY    2
#define SMMNODE_TYPE_HOME          3
#define SMMNODE_TYPE_GOTOLAB       4
#define SMMNODE_TYPE_FOODCHANCE    5
#define SMMNODE_TYPE_FESTIVAL      6

const char* smmObj_getTypeName(int type);

int smmObj_getNodeType(int index);
int smmObj_getNodeCredit(int index);
int smmObj_getNodeEnergy(int index);

const char* smmObj_getGradeName(int grade);

#endif /* smm_object_h */
