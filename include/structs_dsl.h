#ifndef _STRUCTS_DSL_H_
#define _STRUCTS_DSL_H_

#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <math.h>

#define NO_COLOR  "\033[0m"
#define MY_RED    "\033[1;31m"
#define MY_YELLOW "\033[1;33m"
#define MY_BLUE   "\033[1;34m"
#define MY_PURPLE "\033[35m"
#define MY_GREEN  "\033[1;32m"

#define PI 3.1415926535

enum node_type_t {
    NODE_VALUE,
    NODE_VARIABLE,
    NODE_OPERATION
};

enum op_t { OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_POW,
            OP_SIN, OP_COS, OP_TAN, OP_CTAN, OP_LN, OP_LOG, OP_LG,
            OP_ARCSIN, OP_ARCCOS, OP_ARCTG, OP_ARCCTG,
            OP_SH, OP_CH, OP_TH, OP_CTH, OP_FACT }; //TODO check vivod //TODO factorial

struct node_t {
    node_type_t type;
    union {
        double number;
        int    var_index;
        op_t   op;
    } value;
    struct node_t* parent;
    struct node_t* left;
    struct node_t* right;
};

struct variable_t {
    char   name[16];
    double value;
};

struct define_op {
    const char* s;
    op_t       op;
};

const struct define_op ops[] = { //TODO oops
    {"+", OP_ADD},
    {"-", OP_SUB},
    {"*", OP_MUL},
    {"/", OP_DIV},
    {"^", OP_POW},
    {"sin", OP_SIN},
    {"cos", OP_COS},
    {"tg",  OP_TAN},
    {"ctg", OP_CTAN},
    {"ln",  OP_LN},
    {"log", OP_LOG},
    {"lg",  OP_LG},
    {"arcsin", OP_ARCSIN},
    {"arccos", OP_ARCCOS},
    {"arctg",  OP_ARCTG},
    {"arcctg", OP_ARCCTG},
    {"sh", OP_SH},
    {"ch", OP_CH},
    {"th", OP_TH},
    {"cth", OP_CTH}
};

struct tree_t {
    node_t* root;
    size_t  size_of_tree;
    variable_t variables[64];
    size_t  var_count;
};

struct buffer_t {
    const char* data;
    size_t position;
};

enum tree_error_t {
    TREE_OK                    = 0,
    TREE_ERROR_WITH_ALLOCATION = 1,
    ERROR_CHILDREN             = 2
};

//--DSL--
#define DL(n) diff (n->left, var_index)
#define DR(n) diff (n->right, var_index)
#define CL(n) copy_node (n->left)
#define CR(n) copy_node (n->right)
#define ADD(a, b) make_op (OP_ADD, a, b)
#define SUB(a, b) make_op (OP_SUB, a, b)
#define MUL(a, b) make_op (OP_MUL, a, b)
#define DIV(a, b) make_op (OP_DIV, a, b)
#define POW(a, b) make_op (OP_POW, a, b)
#define N(x) make_number (x)
#define SIN(x)  make_unary (OP_SIN, x)
#define COS(x)  make_unary (OP_COS, x)
#define TAN(x)  make_unary (OP_TAN, x)
#define CTAN(x) make_unary (OP_CTAN, x)
#define LN(x)   make_unary (OP_LN, x)
#define LG(x)   make_unary (OP_LG, x)
#define LOG(b, a)  make_op (OP_LOG, b, a)
#define ARCSIN(x)  make_unary (OP_ARCSIN, x)
#define ARCCOS(x)  make_unary (OP_ARCCOS, x)
#define ARCTG(x)   make_unary (OP_ARCTG, x)
#define ARCCTG(x)  make_unary (OP_ARCCTG, x)
#define TH(x)      make_unary (OP_TH, x)
#define CTH(x)     make_unary (OP_CTH, x)
#define SH(x)   make_unary (OP_SH, x)
#define CH(x)   make_unary (OP_CH, x)
#define FACT(x) make_unary (OP_FACT, x)

#define NT  node->type
#define NV  node->value
#define NL  node->left
#define NR  node->right
#define NLT node->left->type
#define NRT node->right->type
#define NLL node->left->left
#define NRL node->right->left
#define NLR node->left->right
#define NRR node->right->right
#define NRV node->right->value
#define NLV node->left->value

#define NEW_TREE(new_root) {.root = new_root, .size_of_tree = tree_size (new_root)}

#define TREE_ASSERT(tree) do {                                                        \
    int _n = tree_verify (tree, __FUNCTION__, __LINE__);                              \
    if (_n != 0) {                                                                    \
        fprintf (stderr, MY_RED "LIST_ASSERT failed (%d errors) at %s:%d\n" NO_COLOR, \
                _n, __FILE__, __LINE__);                                              \
        abort();                                                                      \
    }                                                                                 \
} while (0)

#endif
