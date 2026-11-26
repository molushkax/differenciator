#include "../include/differenciator_funcs.h"

int main () {
    tree_t tree = {};

    FILE* in = fopen ("data/tree_data.txt", "r");
    if (in != NULL) {
        tree.root = read_data_from_file (in, &tree);
        tree.size_of_tree = tree_size (tree.root);
        TREE_ASSERT (&tree);
        fclose (in);
    }

    tree.variables[1].value = 2;
    tree.variables[0].value = 3;

    //double r = eval_tree (tree.root, &tree);
    //printf ("result = %lg\n", r);

    //dump_tree (&tree, "data/differenciator.dot");

    int x_index = -1;
    for (size_t i = 0; i < tree.var_count; i++) {
        if (strcmp (tree.variables[i].name, "x") == 0) {
            x_index = (int)i;
            break;
        }
    }

    if (x_index >= 0) {
        node_t* diff_root = diff (tree.root, x_index);
        diff_root = optimize (diff_root);

        tree_t diff_tree = NEW_TREE (diff_root);

        diff_tree.var_count = tree.var_count;
        memcpy (diff_tree.variables, tree.variables, sizeof (tree.variables));

        TREE_ASSERT (&diff_tree);

        dump_tree (&diff_tree, "data/diff_tree.dot");
        dump_tex (&diff_tree, "data/diff_tree.tex");

        printf ("diff root value = %lg\n", eval_tree (diff_tree.root, &tree));

        tree_free (diff_tree.root);
    }

    tree_free (tree.root);

    return 0;
}
