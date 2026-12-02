#ifndef _DIFF_H_
#define _DIFF_H_

node_t* diff      (const node_t* node, int var_index);
node_t* copy_node (const node_t* node);
node_t* make_number   (double x);
node_t* make_variable (int var_index);
node_t* make_op       (op_t op, node_t* left, node_t* right);
node_t* make_unary    (op_t op, node_t* arg);

#endif
