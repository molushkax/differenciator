#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/read.h"
#include "../include/diff.h"
#include "../include/optimize.h"

void optimize_const (node_t* node, int* n) {
    assert (node != NULL);
    assert (n != NULL);

    if (NL) optimize_const (NL, n);
    if (NR) optimize_const (NR, n);

    if (NT == NODE_OPERATION && op_arity (node->value.op) == 2 && NLT == NODE_VALUE && NRT == NODE_VALUE &&
        NLL == NULL && NLR == NULL && NRL == NULL && NRR == NULL) {
        switch (NV.op) {
            case OP_ADD: NV.number = NL->value.number + NR->value.number; break;
            case OP_SUB: NV.number = NL->value.number - NR->value.number; break;
            case OP_MUL: NV.number = NL->value.number * NR->value.number; break;
            case OP_DIV: NV.number = NL->value.number / NR->value.number; break;
            case OP_POW: NV.number = pow (NL->value.number, NR->value.number); break;
            default: break;
        }

        NT = NODE_VALUE;
        tree_free (NR);
        tree_free (NL);
        NL = NULL;
        NR = NULL;

        (*n)++;
        return;
    }
}

void optimize_1 (node_t* node, int* n) { // optimize: - (- 1) = 1
    assert (node != NULL);
    assert (n != NULL);

    if (NL) optimize_1 (NL, n);
    if (NR) optimize_1 (NR, n);

    if (NT == NODE_OPERATION && NV.op == OP_SUB && NRT == NODE_OPERATION && (NRV.op == OP_MUL || NRV.op == OP_DIV)
        && ((NRL->type == NODE_VALUE && NRL->value.number < 0 && NRL->right == NULL && NRL->left == NULL)
        ||  (NRR->type == NODE_VALUE && NRR->value.number < 0 && NRR->right == NULL && NRR->left == NULL))) {

        node->value.op = OP_ADD;
        if (NRL->type == NODE_VALUE && NRL->value.number < 0) NRL->value.number = -(NRL->value.number);
        if (NRR->type == NODE_VALUE && NRR->value.number < 0) NRR->value.number = -(NRR->value.number);

        (*n)++;
        return;
    }
} //TODO +(-1) = -1

node_t* optimize_2 (node_t* node, int* n) { // optimize: 1 * x = x
    assert (node != NULL);
    assert (n != NULL);

    if (NL) NL = optimize_2 (NL, n);
    if (NR) NR = optimize_2 (NR, n);

    if (NT != NODE_OPERATION || NV.op != OP_MUL) return node;

    if (NRT == NODE_VALUE && NRV.number == 1 && NRL == NULL && NRR == NULL) {
        node_t* new_root = copy_node (NL);
        tree_free (node);
        (*n)++;
        return new_root;
    }

    if (NLT == NODE_VALUE && NLV.number == 1 && NLL == NULL && NLR == NULL) {
        node_t* new_root = copy_node (NR);
        tree_free (node);
        (*n)++;
        return new_root;
    }

    return node;
} //TODO справа и слева равны при умножении значит возведение во вторую степень нужно бы сделать

node_t* optimize_3 (node_t* node, int* n) { // optimize: 0 * x = 0
    assert (node != NULL);
    assert (n != NULL);

    if (NL) NL = optimize_3 (NL, n);
    if (NR) NR = optimize_3 (NR, n);

    if (NT != NODE_OPERATION || NV.op != OP_MUL) return node;

    if (NRT == NODE_VALUE && NRV.number == 0 && NRL == NULL && NRR == NULL) {
        node_t* new_root = copy_node (NR);
        tree_free (node);
        (*n)++;
        return new_root;
    }

    if (NLT == NODE_VALUE && NLV.number == 0 && NLL == NULL && NLR == NULL) {
        node_t* new_root = copy_node (NL);
        tree_free (node);
        (*n)++;
        return new_root;
    }

    return node;
}

node_t* optimize_4 (node_t* node, int* n) { // optimize: 0 + x = x
    assert (node != NULL);
    assert (n != NULL);

    if (NL) NL = optimize_4 (NL, n);
    if (NR) NR = optimize_4 (NR, n);

    if (NT == NODE_OPERATION && NV.op == OP_ADD) {

        if (NRT == NODE_VALUE && NRV.number == 0 && NRL == NULL && NRR == NULL) {
            node_t* new_root = copy_node (NL);
            new_root->parent = node->parent;
            tree_free (node);
            (*n)++;
            return new_root;
        }

        if (NLT == NODE_VALUE && NLV.number == 0 && NLL == NULL && NLR == NULL) {
            node_t* new_root = copy_node (NR);
            new_root->parent = node->parent;
            tree_free (node);
            (*n)++;
            return new_root;
        }
    }

    return node;
}

node_t* optimize_5 (node_t* node, int* n) { // optimize: x ^ 1 = x
    assert (node != NULL);
    assert (n != NULL);

    if (NL) NL = optimize_5 (NL, n);
    if (NR) NR = optimize_5 (NR, n);

    if (NT == NODE_OPERATION && NV.op == OP_POW) {
        // X ^ 1 = X
        if (NRT == NODE_VALUE && NRV.number == 1 && NRL == NULL && NRR == NULL) {
            node_t* new_root = copy_node (NL);
            new_root->parent = node->parent;
            tree_free (node);
            (*n)++;
            return new_root;
        }
    }

    return node;
}

node_t* optimize (node_t* diff_root) {
    assert (diff_root != NULL);

    int n = 1;

    while (n > 0) {
        n = 0;
        optimize_const (diff_root, &n);
        optimize_1 (diff_root, &n);
        diff_root = optimize_2 (diff_root, &n);
        diff_root = optimize_3 (diff_root, &n);
        diff_root = optimize_4 (diff_root, &n);
        diff_root = optimize_5 (diff_root, &n);
        printf ("hello\n");
    }

    return diff_root;
}
