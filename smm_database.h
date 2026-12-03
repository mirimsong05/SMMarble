#ifndef SMM_DATABASE_H
#define SMM_DATABASE_H

#define LISTNO_NODE             0
#define LISTNO_FOODCARD         1
#define LISTNO_FESTCARD         2
#define LISTNO_OFFSET_GRADE     3

int smmdb_addTail(int list_nr, void *obj);     /* 0: success; -1: failure */
int smmdb_deleteData(int list_nr, int index); /* also frees stored object */
int smmdb_len(int list_nr);                 /* -1: invalid list */
void *smmdb_getData(int list_nr, int index);
void smmdb_clearAll(void);                  /* frees every stored object */

#endif
