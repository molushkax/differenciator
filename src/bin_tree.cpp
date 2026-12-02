#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/read.h"
#include "../include/diff.h"
#include "../include/optimize.h"

size_t tree_size (const node_t* node) {
    if (node == NULL) return 0;
    return 1 + tree_size (node->left) + tree_size (node->right);
}

double eval_tree (const node_t* node, tree_t* tree) {
    assert (node != NULL);
    assert (tree != NULL);

    switch (node->type) {
        case NODE_VALUE:    return node->value.number;
        case NODE_VARIABLE: return tree->variables[node->value.var_index].value;
        case NODE_OPERATION: {
            double a = eval_tree (node->left, tree);
            double b = NAN;
            if (node->right) b = eval_tree (node->right, tree);

            switch (node->value.op) {
                case OP_ADD: return a + b;
                case OP_SUB: return a - b;
                case OP_MUL: return a * b;
                case OP_DIV: return a / b;
                case OP_POW: return pow (a, b);
                case OP_LOG: return log (b) / log (a);
                case OP_LN:  return log (a);
                case OP_LG:  return log10 (a);
                case OP_SIN:  return sin (a);
                case OP_COS:  return cos (a);
                case OP_TAN:  return tan (a);
                case OP_CTAN: return 1 / tan (a);
                case OP_ARCSIN: return asin (a);
                case OP_ARCCOS: return acos (a);
                case OP_ARCTG:  return atan (a);
                case OP_ARCCTG: return PI/2 - atan (a);
                case OP_SH:  return sinh (a);
                case OP_CH:  return cosh (a);
                case OP_TH:  return tanh (a);
                case OP_CTH: return cosh (a) / sinh (a);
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
        fprintf(stderr, MY_RED "ERROR: in your tree there is a node with unnormal number of children\n" NO_COLOR);
        n++;
    }

    return n;
}

tree_error_t check_children (node_t* node, int* n) {
    if (node == NULL) return TREE_OK;

    int has_left = (node->left != NULL);
    int has_right = (node->right != NULL);

    if (node->type == NODE_OPERATION) {
        if (op_arity (node->value.op) == 1) {
            if (!has_left) return ERROR_CHILDREN;
        }
        else if (op_arity (node->value.op) == 2) {
            if (!has_left || !has_right) return ERROR_CHILDREN;
        }
    }

    else {
        if (has_right || has_left) return ERROR_CHILDREN;
    }

    (*n) += has_right + has_left;

    if (check_children (node->left, n)  != TREE_OK) return ERROR_CHILDREN;
    if (check_children (node->right, n) != TREE_OK) return ERROR_CHILDREN;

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
            const char* names[] = {"+", "-", "*", "/", "^", "sin", "cos", "tg", "ctg", "ln", "log", "lg",
                                   "arcsin", "arccos", "arctg", "arcctg", "sh", "ch", "th", "cth", "!"};
            snprintf (val_str, sizeof (val_str), "%s", names[node->value.op]);
            shape = "triangle";
            color = "\"#81b5ed\"";
            break;
        }
        default: break;
    }

    fprintf (out, "    n%zu [shape=%s, label=\"{type: %s | val: %s}\", color=\"#3c84a7\", style=filled, fillcolor= %s];\n", my_id, shape, type_str, val_str, color);

    if (node->left) {
        size_t pos_child_id = *id;
        fprintf (out, "    n%zu -> n%zu \n", my_id, pos_child_id);
        dump_node (node->left, out, id, tree);
    }

    if (node->right) {
        size_t neg_child_id = *id;
        fprintf (out, "    n%zu -> n%zu \n", my_id, neg_child_id);
        dump_node (node->right, out, id, tree);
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

void tree_free (node_t* node) {
    if (node == NULL) return;

    tree_free (node->left);
    tree_free (node->right);
    free (node);
}

int op_precedence (op_t op) {
    switch (op) {
        case OP_ADD: case OP_SUB: return 1;

        case OP_MUL: case OP_DIV: return 2;

        case OP_POW: return 3;

        case OP_SIN: case OP_COS: case OP_TAN:
        case OP_CTAN: case OP_LG: case OP_LOG:
        case OP_LN: case OP_ARCSIN: case OP_ARCCOS:
        case OP_ARCTG: case OP_ARCCTG: case OP_SH:
        case OP_CH: case OP_TH: case OP_CTH: return 4;

        case OP_FACT: return 5;

        default: return 0;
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
    printf ("text to tex: %s\n", un);
    if (un != NULL) {
        fprintf (out, "%s\\left(", un);
        tex_node (node->left, out, tree, 0, 0);
        fprintf (out, "\\right)");
        return;
    }

    if (op == OP_LOG) {
        if (NLT == NODE_VALUE && NLV.number == 10) {
            fprintf (out, "\\lg\\left(");
        }

        else {
            fprintf (out, "\\log_{");
            tex_node (NL, out, tree, 0, 0);
            fprintf (out, "}\\left(");
        }

        tex_node (NR, out, tree, 0, 0);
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
        tex_node (node->left, out, tree, 0, 0);
        fprintf (out, "}{");
        tex_node (node->right, out, tree, 0 ,0);
        fprintf (out, "}");
    }

    if (op == OP_FACT) {
        tex_node (node->left, out, tree, 5, 0);
        fprintf (out, "!");
        return;
    }

    else {
        tex_node (node->left, out, tree, my_prec, 0);

        const char* sym = "";
        switch (op) {
            case OP_ADD: sym = " + "; break;
            case OP_SUB: sym = " - "; break;
            case OP_MUL: sym = " \\cdot "; break;
            case OP_POW: sym = "^{"; break;
            default: break;
        }

        fprintf (out, "%s", sym);

        tex_node (node->right, out, tree, my_prec, 1);

        if (op == OP_POW) fprintf (out, "}");
    }

    if (parens) fprintf (out, ")");
}

const char* unary_tex_name (op_t op) {
    switch (op) {
        case OP_SIN: return "\\sin";
        case OP_COS: return "\\cos";
        case OP_TAN: return "\\tan";
        case OP_CTAN: return "\\cot";
        case OP_LN: return "\\ln";
        case OP_LG: return "\\lg";
        case OP_ARCSIN: return "\\arcsin";
        case OP_ARCCOS: return "\\arccos";
        case OP_ARCTG:  return "\\arctan";
        case OP_ARCCTG: return "\\arccot";
        case OP_SH: return "\\sinh";
        case OP_CH: return "\\cosh";
        case OP_TH: return "\\tanh";
        case OP_CTH: return "\\coth";
        case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV:
        case OP_POW: case OP_LOG: case OP_FACT: return NULL;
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

        case OP_SIN: case OP_COS: case OP_TAN: case OP_CTAN:  case OP_LN:  case OP_LG:
        case OP_ARCSIN: case OP_ARCCOS: case OP_ARCTG: case OP_ARCCTG: case OP_SH:
        case OP_CH: case OP_TH: case OP_CTH: OP_FACT: return 1;

        default: return 0;
    }
}
