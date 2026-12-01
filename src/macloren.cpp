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

            if (op_arity (node->value.op) == 1) return make_unary (node->value.op, 1);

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

        if (k + 1 < terms) {
            node_t* next = diff (cur, var_index);
            tree_free (cur);
            cur = optimize (next);
        }
    }

    tree_free (cur);
    return optimize (sum);
}

