#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

/* Private structure: main.c only sees opaque void pointers. */
typedef struct {
    int kind;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int grade;
} smmObject_t;

void *smmObj_genObject(int kind, const char *name, int type,
                       int credit, int energy, int grade)
{
    smmObject_t *obj;
    if (name == NULL)
        return NULL;

    obj = malloc(sizeof(*obj));
    if (obj == NULL)
        return NULL;

    obj->kind = kind;
    strncpy(obj->name, name, MAX_CHARNAME - 1);
    obj->name[MAX_CHARNAME - 1] = '\0';
    obj->type = type;
    obj->credit = credit;
    obj->energy = energy;
    obj->grade = grade;
    return (void *)obj;
}

const char *smmObj_getObjectName(const void *object)
{
    const smmObject_t *obj = (const smmObject_t *)object;
    return obj != NULL ? obj->name : "(null)";
}

int smmObj_getObjectType(const void *object)
{
    const smmObject_t *obj = (const smmObject_t *)object;
    return obj != NULL ? obj->type : -1;
}

int smmObj_getObjectCredit(const void *object)
{
    const smmObject_t *obj = (const smmObject_t *)object;
    return obj != NULL ? obj->credit : 0;
}

int smmObj_getObjectEnergy(const void *object)
{
    const smmObject_t *obj = (const smmObject_t *)object;
    return obj != NULL ? obj->energy : 0;
}

int smmObj_getObjectGrade(const void *object)
{
    const smmObject_t *obj = (const smmObject_t *)object;
    if (obj == NULL || obj->kind != SMMOBJ_KIND_GRADE)
        return -1;
    return obj->grade;
}

const char *smmObj_getTypeName(int type)
{
    static const char *const names[] = {
        "Lecture", "Restaurant", "Laboratory", "Home",
        "Go to Laboratory", "Food Chance", "Festival"
    };
    if (type < 0 || type >= (int)(sizeof names / sizeof names[0]))
        return "Unknown";
    return names[type];
}

const char *smmObj_getGradeName(int grade)
{
    static const char *const names[] = {
        "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
    };
    if (grade < 0 || grade >= (int)(sizeof names / sizeof names[0]))
        return "Unknown";
    return names[grade];
}
