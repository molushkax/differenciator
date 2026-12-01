#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/read.h"
#include "../include/diff.h"
#include "../include/optimize.h"

node_t* read_data_from_file (FILE* in, tree_t* tree) {
    assert (in != NULL);

    fseek (in, 0, SEEK_END);
    size_t file_size = ftell (in);
    fseek (in, 0, SEEK_SET);

    char* file_info = (char*)calloc (file_size + 1, sizeof (char));
    if (file_info == NULL) return NULL;

    size_t read_bytes = fread (file_info, 1, file_size, in);
    file_info[read_bytes] = '\0';

    buffer_t buf = { .data = file_info, .position = 0};

    node_t* root = read_data_from_buffer (&buf, tree);

    free (file_info);

    return root;
}

node_t* read_data_from_buffer (buffer_t* buf, tree_t* tree) {
    assert (buf  != NULL);
    assert (tree != NULL);

    if (skip_spaces_in_buffer (buf) != '(') {
        char text[128] = {};
        buffer_read_word (buf, text, sizeof (text));
        if (strlen (text) == 0) return NULL;

        node_t* node = (node_t*)calloc (1, sizeof (node_t));
        if (node == NULL) return NULL;

        if (!parse_token (text, node, tree)) {
            free (node);
            return NULL;
        }

        return node;
    }

    get_char_from_buffer (buf);

    char text[128] = {};
    buffer_read_word (buf, text, sizeof (text));
    if (strlen (text) == 0) return NULL;

    node_t* node = (node_t*)calloc (1, sizeof (node_t));
    if (node == NULL) return NULL;

    if (!parse_token (text, node, tree)) {
        free (node);
        return NULL;
    }

    node->left = read_data_from_buffer (buf, tree);
    node->right = read_data_from_buffer (buf, tree);

    if (skip_spaces_in_buffer (buf) == ')') get_char_from_buffer (buf);

    if (node->left) (node->left)->parent = node;
    if (node->right) (node->right)->parent = node;

    return node;
}

int parse_token (const char* text, node_t* node, tree_t* tree) {
    assert (text != NULL);
    assert (node != NULL);
    assert (tree != NULL);

    char* end = NULL;
    double num = strtod (text, &end);
    if (end != text && *end == '\0') {
        node->type = NODE_VALUE;
        node->value.number = num;
        return 1;
    }

    size_t number_of_ops = sizeof (ops) / sizeof (ops[0]);

    for (size_t i = 0; i < number_of_ops; i++) {
        if (strcmp (text, ops[i].s) == 0) {
            node->type = NODE_OPERATION;
            node->value.op = ops[i].op;
            return 1;
        }
    }

    for (size_t i = 0; i < tree->var_count; i++) {
        if (strcmp (text, tree->variables[i].name) == 0) {
            node->type = NODE_VARIABLE;
            node->value.var_index = (int)i;
            return 1;
        }
    }

    if (tree->var_count >= 64) return 0;

    strncpy (tree->variables[tree->var_count].name, text, 15);
    tree->variables[tree->var_count].name[15] = '\0';
    tree->variables[tree->var_count].value = 0;

    node->type = NODE_VARIABLE;
    node->value.var_index = (int)tree->var_count;
    tree->var_count++;

    return 1;
}

void buffer_read_word (buffer_t* buf, char* text, size_t max_len) {
    assert (buf != NULL);
    assert (text != NULL);

    size_t i = 0;
    int c = 0;

    while ((c = get_char_from_buffer (buf)) != EOF && isspace (c)) {}
    if (c == EOF) {
        text[0] = '\0';
        return;
    }

    while (c != EOF && !isspace(c) && c != ')' && c != '(') {
        if (i < max_len - 1) {
            text[i++] = (char)c;
        }
        c = get_char_from_buffer (buf);
    }

    text[i] = '\0';

    if (c != EOF) return_back_in_buffer (c, buf);
}

int get_char_from_buffer (buffer_t* buf) {
    assert (buf != NULL);

    if (buf->data[buf->position] == '\0') return EOF;

    return buf->data[buf->position++];
}

void return_back_in_buffer (int c, buffer_t* buf) {
    assert (buf != NULL);

    if (c != EOF && buf->position > 0) buf->position--;
}

int skip_spaces_in_buffer (buffer_t* buf) {
    assert (buf != NULL);

    int c = 0;
    while ((c = get_char_from_buffer (buf)) != EOF && isspace (c)) {}
    if (c != EOF) return_back_in_buffer (c, buf);

    return c;
}
