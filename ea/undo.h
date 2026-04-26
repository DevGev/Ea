#ifndef UNDO_H
#define UNDO_H

#include <util/types.h>

/* The inverse action should be equal 
 * to the negative of the original action. */
#define ACTION_INSERT_CHAR 1
#define ACTION_DELETE_CHAR -1 
#define ACTION_INSERT_LINE 2
#define ACTION_DELETE_LINE -2

void destroy_tree(undo_tree_t* tree);
void action_pop_back(undo_tree_t* tree);
void action_append(undo_tree_t* tree, int t, uint32_t i, uint32_t l, char c, int rx, int ry);
void apply_last_undo_action(document_t* doc, int* rx, int* ry);
void apply_last_undo_cluster(document_t* tree, int* rx, int* ry);
void new_cluster(undo_tree_t* tree);

#endif
