#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/read.h"
#include "../include/diff.h"
#include "../include/optimize.h"
#include "../include/macloren.h"

int main () {
    tree_t tree = {};

    FILE* in = fopen ("data/tree_data.txt", "r");
    if (in != NULL) {
        tree.root = read_data_from_file (in, &tree);
        tree.size_of_tree = tree_size (tree.root);
        dump_tree (&tree, "data/differenciator.dot");
        TREE_ASSERT (&tree);
        fclose (in);
    }

    tree.variables[1].value = 2;
    tree.variables[0].value = 3;

    int x_index = -1;
    for (size_t i = 0; i < tree.var_count; i++) {
        if (strcmp (tree.variables[i].name, "x") == 0) {
            x_index = (int)i;
            break;
        }
    }

    if (x_index >= 0) {
        node_t* diff_root = diff (tree.root, x_index);
        node_t* diff_root_2 = diff (tree.root, x_index);
        diff_root_2 = optimize (diff_root_2);

        tree_t diff_tree = NEW_TREE (diff_root);
        tree_t diff_tree_2 = NEW_TREE (diff_root_2);

        memcpy (diff_tree.variables, tree.variables, sizeof (tree.variables));

        TREE_ASSERT (&diff_tree);

        dump_tree (&diff_tree, "data/diff_tree.dot");
        dump_tex (&diff_tree, "data/diff_tree.tex");
        memcpy (diff_tree_2.variables, tree.variables, sizeof (tree.variables));
        dump_tex (&diff_tree_2, "data/diff_tree_2.tex");

        printf ("diff root value = %lg\n", eval_tree (diff_tree.root, &tree));

        dump_macloren_tex (tree.root, &tree, x_index, 5, "data/macloren.tex");

        tree_free (diff_tree.root);
        tree_free (diff_tree_2.root);
    }

    tree_free (tree.root);

    return 0;
}
