#ifndef _MACLOREN_H_
#define _MACLOREN_H_

node_t* substitute_variable (const node_t* node, int var_index, double value);
node_t* build_macloren      (const node_t* f, int var_index, int terms);
void dump_macloren_tex      (const node_t* f, const tree_t* tree, int var_index, int terms, const char* filename);

#endif
