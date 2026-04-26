#include <undo.h>
#include <document.h>
#include <stdlib.h>

void action_append(undo_tree_t* tree, int t, uint32_t i, uint32_t l, char c, int rx, int ry)
{
    int index = tree->action_count;
    tree->action_count++;
    uint32_t alloc_size = sizeof(undo_action_t) * tree->action_count;
    tree->actions = (undo_action_t*)realloc(tree->actions, alloc_size);

    tree->actions[index].cluster = tree->cluster;
    tree->actions[index].line_number = l;
    tree->actions[index].column = i;
    tree->actions[index].rx = rx;
    tree->actions[index].ry = ry;
    tree->actions[index].c = c;
    tree->actions[index].type = -t;
}

void action_pop_back(undo_tree_t* tree)
{
    tree->action_count--;
    uint32_t alloc_size = sizeof(undo_action_t) * tree->action_count;
    tree->actions = (undo_action_t*)realloc(tree->actions, alloc_size);
}

void destroy_tree(undo_tree_t* tree)
{
    free(tree->actions);
}

void apply_last_undo_action(document_t* doc, int* rx, int* ry)
{
    if (!doc->undo_tree.action_count)
        return;

    undo_action_t* action = &doc->undo_tree.actions[doc->undo_tree.action_count - 1];
    switch (action->type) {
    case ACTION_DELETE_CHAR :
        delete_char(doc, rx, ry, action->column + 1, action->line_number, 0);
        break;

    case ACTION_INSERT_CHAR:
        insert_char(doc, rx, ry, action->column - 1, action->line_number, action->c, 0);
        break;

    case ACTION_DELETE_LINE:
        delete_line(doc, rx, ry, action->line_number + 1, 0);
        break;

    case ACTION_INSERT_LINE:
        insert_line(doc, rx, ry, action->column, action->line_number - 1, 0);
        break;
    };

    *rx = action->rx;
    *ry = action->ry;
    action_pop_back(&doc->undo_tree);
}

void apply_last_undo_cluster(document_t* doc, int* rx, int* ry)
{
    undo_tree_t* tree = &doc->undo_tree;
    uint32_t cluster = tree->cluster - 1;

    while (tree->action_count && tree->actions[tree->action_count - 1].cluster == cluster)
        apply_last_undo_action(doc, rx, ry);
}

void new_cluster(undo_tree_t* tree)
{
    if (tree->cluster == UINT32_MAX - 1)
        exit(1);
    tree->cluster++;
}
