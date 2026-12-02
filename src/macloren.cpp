#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/diff.h"
#include "../include/optimize.h"
#include "../include/macloren.h"

node_t* substitute_variable (const node_t* node, int var_index, double value) {
    if (node == NULL) return NULL;

    switch (node->type) {
        case NODE_VALUE: return copy_node (node);
        case NODE_VARIABLE: return (node->value.var_index == var_index) ? N (value) : copy_node (node);
        case NODE_OPERATION: {
            node_t* l = substitute_variable (node->left, var_index, value);

            if (op_arity (node->value.op) == 1) return make_unary (node->value.op, l);

            node_t* r = substitute_variable (node->right, var_index, value);

            return make_op (node->value.op, l, r);
        }

        default: return NULL;
    }
}

node_t* build_macloren (const node_t* f, int var_index, int terms) {
    assert (f != NULL);
    if (terms <= 0) return N (0);

    node_t* sum = N(0);
    node_t* cur = copy_node (f);

    for (int k = 0; k < terms; k++) {
        node_t* val = optimize (substitute_variable (cur, var_index, 0));

        int if_zero = (val->type == NODE_VALUE && val->value.number == 0);

        if (!if_zero) {
            node_t* term = NULL;
            if (k == 0) {
                term = val;
            }

            else {
                node_t* frac = DIV (val, FACT (N ((double)k)));
                node_t* x = make_variable (var_index);
                node_t* pw = (k == 1) ? x : POW (x, N ((double)k));

                term = MUL (frac, pw);
            }
            sum = ADD (sum, term);
        }

        else tree_free (val);


        if (k + 1 < terms) {
            node_t* next = diff (cur, var_index);
            tree_free (cur);
            cur = optimize (next);
        }
    }

    tree_free (cur);
    return optimize (sum);
}

void dump_macloren_tex (const node_t* f, const tree_t* tree, int var_index, int terms, const char* filename) {
    assert (f != NULL);
    assert (tree != NULL);
    assert (filename != NULL);
    if (terms <= 0) return;

    FILE* out = fopen (filename, "w");
    if (out == NULL) return;

    const char* var = tree->variables[var_index].name;

    fprintf (out, "\\documentclass{article}\n");
    fprintf (out, "usepackage{amsmath}\n");
    fprintf (out, "\\begin{document}\n\\[\n");
    fprintf (out, "f(%s) \\approx ", var);

    node_t* cur = copy_node (f);
    int first = 1;
    int printed = 0;

    for (int k = 0; k < terms; k++) {
        node_t* val = optimize (substitute_variable (cur, var_index, 0));

        int if_zero = (val->type == NODE_VALUE && val->value.number == 0);

        if (!if_zero) {
            if (!first) fprintf (out, " + ");
            first = 0;
            printed++;

            if (k == 0) {
                tex_node (val, out, tree, 0, 0);
            }

            else {
                fprintf (out, "\\frac{");
                tex_node (val, out, tree, 0, 0);
                fprintf (out, "}{%d!}", k);
                if (k == 1) fprintf (out, "%s", var);
                else        fprintf (out, "%s^{%d}", var, k);
            }
        }

        tree_free (val);

        if (k + 1 < terms) {
            node_t* next = diff (cur, var_index);
            tree_free (cur);
            cur = optimize (next);
        }
    }

    if (printed == 0) fprintf (out, "0");

    tree_free (cur);

    fprintf (out, "\n\\]\n\\end{document}\n");
    fclose (out);
}
