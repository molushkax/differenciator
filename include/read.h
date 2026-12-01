#ifndef _READ_H_
#define _READ_H_

node_t* read_data_from_file   (FILE* in, tree_t* tree);
node_t* read_data_from_buffer (buffer_t* buf, tree_t* tree);
int parse_token               (const char* text, node_t* node, tree_t* tree);
void buffer_read_word         (buffer_t* buf, char* text, size_t max_len);
int get_char_from_buffer      (buffer_t* buf);
void return_back_in_buffer    (int c, buffer_t* buf);
int skip_spaces_in_buffer     (buffer_t* buf);

#endif
