#ifndef _BIN_TREE_H_
#define _BIN_TREE_H_

size_t tree_size (const node_t* node);
double eval_tree (const node_t* node, tree_t* tree);
int tree_verify  (tree_t* tree, const char* function_name, int line);
tree_error_t check_children   (node_t* node, int* n);
void print_tree_error_context (tree_t* tree, const char* func, int line);
void cool_print (const char* out_text, int delay);
void dump_node  (const node_t* node, FILE* out, size_t* id, const tree_t* tree);
void dump_tree  (const tree_t* tree, const char* filename);
void tree_free  (node_t* node);
int op_precedence (op_t op);
void tex_node     (const node_t* node, FILE* out, const tree_t* tree, int parent_prec, int is_right);
const char* unary_tex_name (op_t op);
void dump_tex (const tree_t* tree, const char* filename);
int op_arity  (op_t op);

#endif
