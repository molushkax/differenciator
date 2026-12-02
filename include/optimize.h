#ifndef _OPTIMIZE_H_
#define _OPTIMIZE_H_

node_t* optimize_const (node_t* node, int* n);
void optimize_1     (node_t* node, int* n);
node_t* optimize_2  (node_t* node, int* n);
node_t* optimize_3  (node_t* node, int* n);
node_t* optimize_4  (node_t* node, int* n);
node_t* optimize_5  (node_t* node, int* n);
node_t* optimize    (node_t* diff_root);

#endif
