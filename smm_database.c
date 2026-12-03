#include "smm_common.h"
#include "smm_database.h"

#define MAX_LIST (LISTNO_OFFSET_GRADE + MAX_PLAYER)

typedef struct node {
    int index;
    void *obj;
    struct node *next;
    struct node *prev;
} node_t;

static node_t *heads[MAX_LIST];
static node_t *tails[MAX_LIST];
static int lengths[MAX_LIST];

static int validList(int list_nr)
{
    return list_nr >= 0 && list_nr < MAX_LIST;
}

static node_t *getNode(int list_nr, int index)
{
    node_t *p;
    int i;
    if (!validList(list_nr) || index < 0 || index >= lengths[list_nr])
        return NULL;

    if (index <= lengths[list_nr] / 2) {
        p = heads[list_nr];
        for (i = 0; i < index; ++i)
            p = p->next;
    } else {
        p = tails[list_nr];
        for (i = lengths[list_nr] - 1; i > index; --i)
            p = p->prev;
    }
    return p;
}

int smmdb_addTail(int list_nr, void *obj)
{
    node_t *p;
    if (!validList(list_nr) || obj == NULL)
        return -1;

    p = malloc(sizeof(*p));
    if (p == NULL)
        return -1;
    p->index = lengths[list_nr];
    p->obj = obj;
    p->next = NULL;
    p->prev = tails[list_nr];

    if (tails[list_nr] != NULL)
        tails[list_nr]->next = p;
    else
        heads[list_nr] = p;
    tails[list_nr] = p;
    ++lengths[list_nr];
    return 0;
}

int smmdb_deleteData(int list_nr, int index)
{
    node_t *p = getNode(list_nr, index);
    node_t *next;
    if (p == NULL)
        return -1;
    next = p->next;

    if (p->prev != NULL)
        p->prev->next = p->next;
    else
        heads[list_nr] = p->next;
    if (p->next != NULL)
        p->next->prev = p->prev;
    else
        tails[list_nr] = p->prev;

    free(p->obj);
    free(p);
    --lengths[list_nr];
    while (next != NULL) {
        --next->index;
        next = next->next;
    }
    return 0;
}

int smmdb_len(int list_nr)
{
    return validList(list_nr) ? lengths[list_nr] : -1;
}

void *smmdb_getData(int list_nr, int index)
{
    node_t *p = getNode(list_nr, index);
    return p != NULL ? p->obj : NULL;
}

void smmdb_clearAll(void)
{
    int list_nr;
    for (list_nr = 0; list_nr < MAX_LIST; ++list_nr) {
        node_t *p = heads[list_nr];
        while (p != NULL) {
            node_t *next = p->next;
            free(p->obj);
            free(p);
            p = next;
        }
        heads[list_nr] = NULL;
        tails[list_nr] = NULL;
        lengths[list_nr] = 0;
    }
}
