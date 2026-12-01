#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/read.h"
#include "../include/diff.h"
#include "../include/optimize.h"

node_t* diff (const node_t* node, int var_index) {
    assert (node != NULL);

    switch (node->type) {
        case NODE_VALUE:
            return N(0);
        case NODE_VARIABLE:
            return N (node->value.var_index == var_index ? 1 : 0);
        case NODE_OPERATION:
            switch (node->value.op) {
                case OP_ADD: return ADD (DL (node), DR (node));
                case OP_SUB: return SUB (DL (node), DR (node));
                case OP_MUL: return ADD (MUL (DL (node), CR (node)),
                                         MUL (CL (node), DR (node)));
                case OP_DIV: return DIV (SUB (MUL (DL (node), CR (node)),
                                              MUL (CL (node), DR (node))),
                                         MUL (CR (node), CR (node)));
                case OP_POW: return MUL (POW (CL (node), CR (node)),
                                              ADD (MUL (DR (node), LN (CL (node))),
                                                   MUL (CR (node), DIV (DL (node), CL (node)))));
                case OP_SIN:  return MUL (COS (CL (node)), DL (node));
                case OP_COS:  return MUL (MUL (N (-1), SIN (CL (node))), DL (node));
                case OP_TAN:  return DIV (DL (node), POW (COS (CL (node)), N (2)));
                case OP_CTAN: return DIV (MUL (N (-1), DL (node)), POW (SIN (CL (node)), N (2)));
                case OP_LN:   return DIV (DL (node), CL (node));
                case OP_LG:   return DIV (DL (node), MUL (CL (node), N (log (10))));
                case OP_LOG:  return diff (DIV (CR (node), CL (node)), var_index);
                case OP_ARCSIN: return DIV (DL (node),
                                            POW (SUB (N (1), POW (CL (node), N(2))), N(0.5)));
                case OP_ARCCOS: return MUL (N (-1),
                                            DIV (DL (node),
                                                 POW (SUB (N (1), POW (CL (node), N(2))), N(0.5))));
                case OP_ARCTG:  return DIV (DL (node),
                                            ADD (N (1), POW (CL (node), N (2)))); //TODO упрощалка с арктангенс от тангенса это просто х и остальные тож
                case OP_ARCCTG: return MUL (N (-1),
                                            DIV (DL (node),
                                                 ADD (N (1), POW (CL (node), N (2)))));
                case OP_SH:  return MUL (DL (node), CH (CL (node)));
                case OP_CH:  return MUL (DL (node), SH (CL (node)));
                case OP_TH:  return DIV (DL (node), POW (CH (CL (node)), N (2)));
                case OP_CTH: return MUL (N (-1), DIV (DL (node), POW (SH (CL (node)), N (2))));
                default: return N (0);
            }
        default: return N (0);
    }
}

node_t* make_number (double x) {
    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) return NULL;

    n->type = NODE_VALUE;
    n->value.number = x;

    return n;
}

node_t* make_variable (int var_index) {
    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) return NULL;

    n->type = NODE_VARIABLE;
    n->value.var_index = var_index;

    return n;
}

node_t* make_op (op_t op, node_t* left, node_t* right) {
    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) {
        tree_free (left);
        tree_free (right);

        return NULL;
    }

    n->type = NODE_OPERATION;
    n->value.op = op;
    n->left = left;
    n->right = right;
    if (left)  left->parent  = n;
    if (right) right->parent = n;

    return n;
}

node_t* make_unary (op_t op, node_t* arg) {
    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) {
        tree_free (arg);
        return NULL;
    }

    n->type = NODE_OPERATION;
    printf ("type: %d\n", n->type);
    n->value.op = op;
    printf ("value.op: %d\n", n->value.op);
    n->left = arg;
    n->right = NULL;

    if (arg) arg->parent = n;

    return n;
}

node_t* copy_node (const node_t* node) {
    if (node == NULL) return NULL;

    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) return NULL;

    n->type   = node->type;
    n->value  = node->value;
    n->parent = NULL;

    n->left = copy_node (node->left);
    n->right = copy_node (node->right);
    if (n->left) n->left->parent = n;
    if (n->right) n->right->parent = n;

    return n;
}
