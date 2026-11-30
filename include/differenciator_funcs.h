#ifndef _DIFFERENCIATOR_FUNCS_H_
#define _DIFFERENCIATOR_FUNCS_H_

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

enum node_type_t {
    NODE_VALUE,
    NODE_VARIABLE,
    NODE_OPERATION
};

enum op_t { OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_POW,
            OP_SIN, OP_COS, OP_TAN, OP_CTAN, OP_LN, OP_LOG, OP_LG }; //TODO гиперболические и арк что-То тож в идеале

struct node_t {
    node_type_t type;
    union {
        double number;
        int    var_index;
        op_t   op;
    } value;
    struct node_t* parent;
    struct node_t* positive;
    struct node_t* negative;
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
    {"+", OP_ADD },
    {"-", OP_SUB },
    {"*", OP_MUL },
    {"/", OP_DIV },
    {"^", OP_POW },
    {"sin", OP_SIN},
    {"cos", OP_COS},
    {"tg",  OP_TAN},
    {"ctg", OP_CTAN},
    {"ln",  OP_LN},
    {"log", OP_LOG},
    {"lg",  OP_LG}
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

node_t* read_data_from_file   (FILE* in, tree_t* tree);
node_t* read_data_from_buffer (buffer_t* buf, tree_t* tree);
int parse_token               (const char* text, node_t* node, tree_t* tree);
void buffer_read_word         (buffer_t* buf, char* text, size_t max_len);
int get_char_from_buffer      (buffer_t* buf);
void return_back_in_buffer    (int c, buffer_t* buf);
int skip_spaces_in_buffer     (buffer_t* buf);
size_t tree_size              (const node_t* node);
double eval_tree              (const node_t* node, tree_t* tree);
int tree_verify               (tree_t* tree, const char* function_name, int line);
tree_error_t check_children   (node_t* node, int* n);
void print_tree_error_context (tree_t* tree, const char* func, int line);
void cool_print               (const char* out_text, int delay);
void dump_node                (const node_t* node, FILE* out, size_t* id, const tree_t* tree);
void dump_tree                (const tree_t* tree, const char* filename);

node_t* make_number   (double x);
node_t* make_variable (int var_index);
node_t* make_op       (op_t op, node_t* left, node_t* right);
node_t* make_unary    (op_t op, node_t* arg);
node_t* copy_node     (const node_t* node);
void    tree_free     (node_t* node);
node_t* diff          (const node_t* node, int var_index);
int op_precedence     (op_t op);
void tex_node         (const node_t* node, FILE* out, const tree_t* tree, int parent_prec, int is_right);
void dump_tex         (const tree_t* tree, const char* filename);
const char* unary_tex_name (op_t op);
int op_arity          (op_t op); //чтоб понять бинарная или унарная
void optimize_const   (node_t* node, int* n);
void optimize_1       (node_t* node, int* n);
node_t* optimize_2    (node_t* node, int* n);
node_t* optimize_3    (node_t* node, int* n);
node_t* optimize_4    (node_t* node, int* n);
node_t* optimize_5    (node_t* node, int* n);
node_t* optimize      (node_t* node);

//--DSL--
#define DL(n) diff (n->positive, var_index)
#define DR(n) diff (n->negative, var_index)
#define CL(n) copy_node (n->positive)
#define CR(n) copy_node (n->negative)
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

#define NT  node->type
#define NV  node->value
#define NP  node->positive
#define NN  node->negative
#define NPT node->positive->type
#define NNT node->negative->type
#define NPP node->positive->positive
#define NNP node->negative->positive
#define NPN node->positive->negative
#define NNN node->negative->negative
#define NNV node->negative->value
#define NPV node->positive->value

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
