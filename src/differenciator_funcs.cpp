#include "../include/differenciator_funcs.h"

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

    node->positive = read_data_from_buffer (buf, tree);
    node->negative = read_data_from_buffer (buf, tree);

    if (skip_spaces_in_buffer (buf) == ')') get_char_from_buffer (buf);

    if (node->positive) (node->positive)->parent = node;
    if (node->negative) (node->negative)->parent = node;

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

size_t tree_size (const node_t* node) {
    if (node == NULL) return 0;
    return 1 + tree_size (node->positive) + tree_size (node->negative);
}

double eval_tree (const node_t* node, tree_t* tree) {
    assert (node != NULL);
    assert (tree != NULL);

    switch (node->type) {
        case NODE_VALUE:    return node->value.number;
        case NODE_VARIABLE: return tree->variables[node->value.var_index].value;
        case NODE_OPERATION: {
            double a = eval_tree (node->positive, tree);
            double b = NAN;
            if (node->negative) b = eval_tree (node->negative, tree);

            switch (node->value.op) {
                case OP_ADD: return a + b;
                case OP_SUB: return a - b;
                case OP_MUL: return a * b;
                case OP_DIV: return a / b;
                case OP_POW: return pow (a, b);
                case OP_LOG: return log (b) / log (a);
                case OP_SIN: return sin (a);
                case OP_COS: return cos (a);
                case OP_TAN: return tan (a);
                case OP_CTAN: return 1 / tan (a);
                case OP_LN:  return log (a);
                case OP_LG: return log10 (a);
                default:     return 0;
            }
        }
        default: return 0;
    }
}

int tree_verify (tree_t* tree, const char* function_name, int line) {
    if (tree == NULL) return 1;
    int n = 0;

    if (tree->size_of_tree < 1) {
        print_tree_error_context (tree, function_name, line);
        fprintf(stderr, MY_RED "ERROR: size of tree is less than 1, it's abnormal\n" NO_COLOR);
        n++;
    }

    int check_children_value = 0;
    if (check_children (tree->root, &check_children_value) != TREE_OK) {
        print_tree_error_context (tree, function_name, line);
        fprintf(stderr, MY_RED "ERROR: in your tree there is a node with only one child\n" NO_COLOR);
        n++;
    }

    return n;
}
tree_error_t check_children (node_t* node, int* n) {
    if (node == NULL) return TREE_OK;

    int has_pos = (node->positive != NULL);
    int has_neg = (node->negative != NULL);

    if (node->type == NODE_OPERATION && op_arity (node->value.op) == 1) {
        if (!has_pos) return ERROR_CHILDREN;
    }

    else {
        if (has_pos != has_neg) return ERROR_CHILDREN;
    }

    (*n) += has_pos + has_neg;

    if (check_children (node->positive, n) != TREE_OK) return ERROR_CHILDREN;
    if (check_children (node->negative, n) != TREE_OK) return ERROR_CHILDREN;

    return TREE_OK;
}

void print_tree_error_context (tree_t* tree, const char* func, int line) {
    fprintf(stderr,
            "Error context:\n"
            "  file:       %s\n"
            "  function:   %s\n"
            "  line:       %d\n"
            "  struct:     tree_t at %p\n",
            __FILE__, func, line, (void*)tree);

    if (tree != NULL) {
        fprintf(stderr,
            "  tree: %p\n"
            "  size:      %zu\n",
            (void*)tree,
            tree->size_of_tree);
    }

    else {
        fprintf(stderr, "\n");
    }
}

void cool_print (const char* out_text, int delay) {
    assert (out_text != NULL);

    for (unsigned int i = 0;  i < strlen (out_text); i++) {
        putchar (out_text [i]);
        fflush (stdout);
        usleep (delay * 1000);
    }
}

void dump_node (const node_t* node, FILE* out, size_t* id, const tree_t* tree) {
    assert (out != NULL);
    assert (id != NULL);
    assert (tree != NULL);
    if (node == NULL) return;

    size_t my_id = (*id)++;
    const char* type_str = "?";
    char val_str[64] = "?";
    const char* shape = {};
    const char* color = {};

    switch (node->type) {
        case NODE_VALUE: {
            type_str = "VALUE";
            snprintf (val_str, sizeof (val_str), "%lg", node->value.number);
            shape = "rect";
            color = "\"#36efc1\"";
            break;
        }
        case NODE_VARIABLE: {
            type_str = "VAR";
            snprintf (val_str, sizeof (val_str), "%s",
                      tree->variables[node->value.var_index].name);
            shape = "circle";
            color = "\"#ed81bc\"";
            break;
        }
        case NODE_OPERATION: {
            type_str = "OP";
            const char* names[] = {"+", "-", "*", "/", "^", "sin", "cos", "tg", "ctg", "ln", "log", "lg"};
            snprintf (val_str, sizeof (val_str), "%s", names[node->value.op]);
            shape = "triangle";
            color = "\"#81b5ed\"";
            break;
        }
        default: break;
    }

    fprintf (out, "    n%zu [shape=%s, label=\"{type: %s | val: %s}\", color=\"#3c84a7\", style=filled, fillcolor= %s];\n", my_id, shape, type_str, val_str, color);

    if (node->positive) {
        size_t pos_child_id = *id;
        fprintf (out, "    n%zu -> n%zu \n", my_id, pos_child_id);
        dump_node (node->positive, out, id, tree);
    }

    if (node->negative) {
        size_t neg_child_id = *id;
        fprintf (out, "    n%zu -> n%zu \n", my_id, neg_child_id);
        dump_node (node->negative, out, id, tree);
    }
}

void dump_tree (const tree_t* tree, const char* filename) {
    if (tree == NULL || tree->root == NULL) return;

    FILE* out = fopen (filename, "w");
    if (out == NULL) return;

    fprintf (out, "digraph Tree {\n");
    fprintf (out, "    node [shape=box, fontsize=12];\n");
    fprintf (out, "    graph [overlap=false, splines=true];\n");
    size_t id = 0;
    dump_node (tree->root, out, &id, tree);

    fprintf (out, "}\n");
    fclose (out);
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
    n->positive = left;
    n->negative = right;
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
    n->value.op = op;
    n->positive = arg;
    n->negative = NULL;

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

    n->positive = copy_node (node->positive);
    n->negative = copy_node (node->negative);
    if (n->positive) n->positive->parent = n;
    if (n->negative) n->negative->parent = n;

    return n;
}

void tree_free (node_t* node) {
    if (node == NULL) return;

    tree_free (node->positive);
    tree_free (node->negative);
    free (node);
}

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
                case OP_POW: {
                    bool lvar = NP && NP->type == NODE_VARIABLE;
                    bool lnum = NP && NP->type == NODE_VALUE;
                    bool rvar = NN && NN->type == NODE_VARIABLE;
                    bool rnum = NN && NN->type == NODE_VALUE;

                    if (lvar && rnum) {
                        double n = NN->value.number;
                        return MUL (MUL (N (n), POW (CL (node), N (n - 1))), DL (node));
                    }

                    else if (lnum && rvar) {
                        return MUL (MUL (CL (node), LN (CL (node))), DR (node));
                    }

                    else {
                        return MUL (MUL (CL (node), ADD (LN (CL (node)), N (1))), DL (node));
                    }
                }
                case OP_SIN:  return MUL (COS (CL (node)), DL (node));
                case OP_COS:  return MUL (MUL (N (-1), SIN (CL (node))), DL (node));
                case OP_TAN:  return DIV (DL (node), POW (COS (CL (node)), N (2)));
                case OP_CTAN: return DIV (MUL (N (-1), DL (node)), POW (SIN (CL (node)), N (2)));
                case OP_LN:   return DIV (DL (node), CL (node));
                case OP_LG:   return DIV (DL (node), MUL (CL (node), N (log (10))));
                case OP_LOG:  return DIV (DR (node), MUL (CR (node), LN (CL (node))));
                default: return N (0);
            }
        default: return N (0);
    }
}

int op_precedence (op_t op) {
    switch (op) {
        case OP_ADD: case OP_SUB: return 1;
        case OP_MUL: case OP_DIV: return 2;
        case OP_POW: return 3;
        case OP_SIN: case OP_COS: case OP_TAN:
        case OP_CTAN: case OP_LG: case OP_LOG:
        case OP_LN: return 4;
        default:     return 0;
    }
}

void tex_node (const node_t* node, FILE* out, const tree_t* tree, int parent_prec, int is_right) {
    assert (out != NULL);
    assert (tree != NULL);

    if (node == NULL) return;

    if (node->type == NODE_VALUE) {
        fprintf (out, "%lg", node->value.number);
        return;
    }

    if (node->type == NODE_VARIABLE) {
        fprintf (out, "%s", tree->variables[node->value.var_index].name);
        return;
    }

    op_t op = node->value.op;

    const char* un = unary_tex_name (op);
    if (un != NULL) {
        fprintf (out, "%s\\left(", un);
        tex_node (node->positive, out, tree, 0, 0);
        fprintf (out, "\\right)");
        return;
    }

    if (op == OP_LOG) {
        if (NPT == NODE_VALUE && NPV.number == 10) {
            fprintf (out, "\\lg\\left(");
        }

        else {
            fprintf (out, "\\log_{");
            tex_node (NP, out, tree, 0, 0);
            fprintf (out, "}\\left(");
        }

        tex_node (NN, out, tree, 0, 0);
        fprintf (out, "\\right)");
        return;
    }

    int my_prec = op_precedence (op);
    int parens = 0;

    if (my_prec < parent_prec) parens = 1;
    else if (my_prec == parent_prec && is_right && (op == OP_SUB || op == OP_DIV)) parens = 1;

    if (parens) fprintf (out, "(");

    if (op == OP_DIV) {
        fprintf (out, "\\frac{");
        tex_node (node->positive, out, tree, 0, 0);
        fprintf (out, "}{");
        tex_node (node->negative, out, tree, 0 ,0);
        fprintf (out, "}");
    }

    else {
        tex_node (node->positive, out, tree, my_prec, 0);

        const char* sym = "";
        switch (op) {
            case OP_ADD: sym = " + "; break;
            case OP_SUB: sym = " - "; break;
            case OP_MUL: sym = " \\cdot "; break;
            case OP_POW: sym = "^{"; break;
            default: break;
        }

        fprintf (out, "%s", sym);

        tex_node (node->negative, out, tree, my_prec, 1);

        if (op == OP_POW) fprintf (out, "}");
    }

    if (parens) fprintf (out, ")");
}

const char* unary_tex_name (op_t op) {
    switch (op) {
        case OP_SIN: return "\\sin";
        case OP_COS: return "\\cos";
        case OP_TAN: return "\\tg";
        case OP_CTAN: return "\\ctg";
        case OP_LN: return "\\ln";
        case OP_LG: return "\\lg";
        case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV:
        case OP_POW: case OP_LOG: return NULL;
        default: return NULL;
    }
}

void dump_tex (const tree_t* tree, const char* filename) {
    assert (tree != NULL);
    assert (filename != NULL);

    FILE* out = fopen (filename, "w");
    if (out == NULL) return;

    fprintf (out, "\\documentclass{article}\n");
    fprintf (out, "\\usepackage{amsmath}\n");
    fprintf (out, "\\begin{document}\n");
    fprintf (out, "\\[\n");

    tex_node (tree->root, out, tree, 0, 0);

    fprintf (out, "\n\\]\n");
    fprintf (out, "\\end{document}\n");
    fclose (out);

    #ifdef _WIN32
        char cmd[512];
        snprintf (cmd, sizeof (cmd),
                "pdflatex -interaction=nonstopmode -output-directory=data %s > NUL 2>&1",
                filename);
        system (cmd);
    #endif
}

int op_arity (op_t op) {
    switch (op) {
        case OP_ADD: case OP_SUB: case OP_MUL:  case OP_DIV: case OP_POW: case OP_LOG: return 2;
        case OP_SIN: case OP_COS: case OP_TAN: case OP_CTAN:  case OP_LN:  case OP_LG: return 1;
        default: return 0;
    }
}

void optimize_const (node_t* node, int* n) {
    assert (node != NULL);
    assert (n != NULL);

    if (NP) optimize_const (NP, n);
    if (NN) optimize_const (NN, n);

    if (NT == NODE_OPERATION && op_arity (node->value.op) == 2 && NPT == NODE_VALUE && NNT == NODE_VALUE &&
        NPP == NULL && NPN == NULL && NNP == NULL && NNN == NULL) {
        switch (NV.op) {
            case OP_ADD: NV.number = NP->value.number + NN->value.number; break;
            case OP_SUB: NV.number = NP->value.number - NN->value.number; break;
            case OP_MUL: NV.number = NP->value.number * NN->value.number; break;
            case OP_DIV: NV.number = NP->value.number / NN->value.number; break;
            case OP_POW: NV.number = pow (NP->value.number, NN->value.number); break;
            default: break;
        }

        NT = NODE_VALUE;
        tree_free (NN);
        tree_free (NP);
        NP = NULL;
        NN = NULL;

        (*n)++;
        return;
    }
}

void optimize_1 (node_t* node, int* n) { // optimize: - (- 1) = 1
    assert (node != NULL);
    assert (n != NULL);

    if (NP) optimize_1 (NP, n);
    if (NN) optimize_1 (NN, n);

    if (NT == NODE_OPERATION && NV.op == OP_SUB && NNT == NODE_OPERATION && (NNV.op == OP_MUL || NNV.op == OP_DIV)
        && ((NNP->type == NODE_VALUE && NNP->value.number < 0 && NNP->negative == NULL && NNP->positive == NULL)
        ||  (NNN->type == NODE_VALUE && NNN->value.number < 0 && NNN->negative == NULL && NNN->positive == NULL))) {

        node->value.op = OP_ADD;
        if (NNP->type == NODE_VALUE && NNP->value.number < 0) NNP->value.number = -(NNP->value.number);
        if (NNN->type == NODE_VALUE && NNN->value.number < 0) NNN->value.number = -(NNN->value.number);

        (*n)++;
        return;
    }
} //TODO +(-1) = -1

node_t* optimize_2 (node_t* node, int* n) { // optimize: 1 * x = x
    assert (node != NULL);
    assert (n != NULL);

    if (NP) NP = optimize_2 (NP, n);
    if (NN) NN = optimize_2 (NN, n);

    if (NT != NODE_OPERATION || NV.op != OP_MUL) return node;

    if (NNT == NODE_VALUE && NNV.number == 1 && NNP == NULL && NNN == NULL) {
        node_t* new_root = copy_node (NP);
        tree_free (node);
        (*n)++;
        return new_root;
    }

    if (NPT == NODE_VALUE && NPV.number == 1 && NPP == NULL && NPN == NULL) {
        node_t* new_root = copy_node (NN);
        tree_free (node);
        (*n)++;
        return new_root;
    }

    return node;
} //TODO справа и слева равны при умножении значит возведение во вторую степень нужно бы сделать

node_t* optimize_3 (node_t* node, int* n) { // optimize: 0 * x = 0
    assert (node != NULL);
    assert (n != NULL);

    if (NP) NP = optimize_3 (NP, n);
    if (NN) NN = optimize_3 (NN, n);

    if (NT != NODE_OPERATION || NV.op != OP_MUL) return node;

    if (NNT == NODE_VALUE && NNV.number == 0 && NNP == NULL && NNN == NULL) {
        node_t* new_root = copy_node (NN);
        tree_free (node);
        (*n)++;
        return new_root;
    }

    if (NPT == NODE_VALUE && NPV.number == 0 && NPP == NULL && NPN == NULL) {
        node_t* new_root = copy_node (NP);
        tree_free (node);
        (*n)++;
        return new_root;
    }

    return node;
}

node_t* optimize_4 (node_t* node, int* n) { // optimize: 0 + x = x
    assert (node != NULL);
    assert (n != NULL);

    if (NP) NP = optimize_4 (NP, n);
    if (NN) NN = optimize_4 (NN, n);

    if (NT == NODE_OPERATION && NV.op == OP_ADD) {

        if (NNT == NODE_VALUE && NNV.number == 0 && NNP == NULL && NNN == NULL) {
            node_t* new_root = copy_node (NP);
            new_root->parent = node->parent;
            tree_free (node);
            (*n)++;
            return new_root;
        }

        if (NPT == NODE_VALUE && NPV.number == 0 && NPP == NULL && NPN == NULL) {
            node_t* new_root = copy_node (NN);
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

    if (NP) NP = optimize_5 (NP, n);
    if (NN) NN = optimize_5 (NN, n);

    if (NT == NODE_OPERATION && NV.op == OP_POW) {
        // X ^ 1 = X
        if (NNT == NODE_VALUE && NNV.number == 1 && NNP == NULL && NNN == NULL) {
            node_t* new_root = copy_node (NP);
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
        printf ("hello, my stupid programmer 3\n");
        optimize_const (diff_root, &n);
        printf ("hello, my stupid programmer 4\n");
        optimize_1 (diff_root, &n);
        diff_root = optimize_2 (diff_root, &n);
        diff_root = optimize_3 (diff_root, &n);
        diff_root = optimize_4 (diff_root, &n);
        diff_root = optimize_5 (diff_root, &n);
        printf ("hello\n");
    }

    return diff_root;
}
