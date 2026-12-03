#ifndef SMM_OBJECT_H
#define SMM_OBJECT_H

#define SMMOBJ_KIND_NODE      0
#define SMMOBJ_KIND_GRADE     1
#define SMMOBJ_KIND_FOODCARD  2
#define SMMOBJ_KIND_FESTCARD  3

#define SMMNODE_TYPE_LECTURE     0
#define SMMNODE_TYPE_RESTAURANT  1
#define SMMNODE_TYPE_LABORATORY  2
#define SMMNODE_TYPE_HOME        3
#define SMMNODE_TYPE_GOTOLAB     4
#define SMMNODE_TYPE_FOODCHANCE  5
#define SMMNODE_TYPE_FESTIVAL    6

/* Encapsulation: callers never access the object's struct members directly. */
void *smmObj_genObject(int object_kind, const char *name,
                       int type, int credit, int energy, int grade);
const char *smmObj_getObjectName(const void *object);
int smmObj_getObjectType(const void *object);
int smmObj_getObjectCredit(const void *object);
int smmObj_getObjectEnergy(const void *object);
int smmObj_getObjectGrade(const void *object);
const char *smmObj_getTypeName(int type);
const char *smmObj_getGradeName(int grade);

#endif
