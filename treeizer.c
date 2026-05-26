#include <string.h>
#include "tokenizer.c"

typedef enum _TreeNodeType
{
    tnAddress,
    tnAssignment,
    tnBlock,
    tnCall,
    tnConditional,
    tnDeclaration,
    tnEOC,
    tnGlobal,
    tnIdentity,
    tnPrint,    // Temporary and will be removed after adding putchar function.
    tnValue,
    tnVariable,
} TreeNodeType;

static char *treenodetype_to_str(const TreeNodeType tt)
{
    switch (tt)
    {
        case tnAddress:
        {
            return "Address";
        }
        case tnAssignment:
        {
            return "Assignment";
        }
        case tnBlock:
        {
            return "Block";
        }
        case tnCall:
        {
            return "Call";
        }
        case tnConditional:
        {
            return "Conditional";
        }
        case tnDeclaration:
        {
            return "Declaraction";
        }
        case tnEOC:
        {
            return "EOC";
        }
        case tnGlobal:
        {
            return "Global";
        }
        case tnIdentity:
        {
            return "Identity";
        }
        case tnPrint:
        {
            return "Print";
        }
        case tnValue:
        {
            return "Value";
        }
        case tnVariable:
        {
            return "Variable";
        }
    }
    return nullptr;
}

/*
    If no extra value, value is nullptr.
*/
typedef struct _TreeNode
{
    TreeNodeType type;
    char *value;
    struct _TreeNode **child;
} TreeNode;

void print_tree(const TreeNode *const tree, const int depth)
{
    for (int i = depth; i--;)
    {
        print(stdout, " ");
    }
    print(stdout, "%s", treenodetype_to_str(tree->type));
    if (tree->type == tnValue)
    {
        print(stdout, "(%c)", tree->value ? 'T' : 'F');
    }
    else if (tree->value)
    {
        print(stdout, "(\"%s\")", tree->value);
    }
    print(stdout, "\n");
    for (int i = depth; i--;)
    {
        print(stdout, " ");
    }
    print(stdout, "(\n");
    for (int i = 0; tree->child[i]->type != tnEOC; ++i)
    {
        print_tree(tree->child[i], depth + 2);
    }
    for (int i = depth; i--;)
    {
        print(stdout, " ");
    }
    print(stdout, ")\n");
}

void free_tree(TreeNode *const tree)
{
    if (tree->value && tree->type != tnValue && *tree->value)
    {
        free(tree->value);
    }
    TreeNode **t = tree->child;
    for (; (*tree->child)->type != tnEOC; ++tree->child)
    {
        free_tree(*tree->child);
    }
    free(t);
    free(tree);
}

const Token *token;
TreeNode *eoc;

static TreeNode *block(void)
{
    /*
        Block => : .var/.! #F/#T/.var/.!/.`/`func Block
               | ( Block ) Block
               | ! Identity Block
               | { Block } Block
               | ? #F/#T/.var/.! ( Block ) ( Block ) Block
               | $ Identity/. Block
               | Identity Block
               | nul
    */
    switch (token->type)
    {
        case tAssignment:
        {
            ++token;
            if (token->type != tVariable)
            {
                err(ERR_MSG_SYNTAX, "Variable", tokentype_to_str(token->type));
                return nullptr;
            }
            ++token;
            TreeNode *const t0 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t0)
            {
                return nullptr;
            }
            t0->type = tnVariable;
            switch (token->type)
            {
                case tAddress:
                {
                    t0->value = "";
                    break;
                }
                case tCall:
                {
                    t0->value = nullptr;
                    break;
                }
                case tIdentity:
                {
                    t0->value = strdup(token->value);
                    if (!t0->value)
                    {
                        free(t0);
                        return nullptr;
                    }
                    break;
                }
                default:
                {
                    err(ERR_MSG_SYNTAX, "Call or Identity", tokentype_to_str(token->type));
                    return nullptr;
                }
            }
            TreeNode **const t1 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t1)
            {
                free(t0->value);
                free(t0);
                return nullptr;
            }
            t1[0] = eoc;
            t0->child = t1;
            ++token;
            TreeNode *const t2 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t2)
            {
                free(t0->value);
                free(t0);
                free(t1);
                return nullptr;
            }
            switch (token->type)
            {
                case tAddress:
                {
                    ++token;
                    t2->type = tnAddress;
                    t2->value = strdup(token->value);
                    if (!t2->value)
                    {
                        err(ERR_MSG_STRDUP, token->value);
                        free(t0->value);
                        free(t0);
                        free(t1);
                        free(t2);
                        return nullptr;
                    }
                    break;
                }
                case tConstant:
                {
                    ++token;
                    if (token->type != tIdentity || (strcmp(token->value, "F") && strcmp(token->value, "T")))
                    {
                        err(ERR_MSG_SYNTAX, "Identity(F) or Identity(T)", tokentype_to_str(token->type));
                        free(t0->value);
                        free(t0);
                        free(t1);
                        free(t2);
                        return nullptr;
                    }
                    t2->type = tnValue;
                    t2->value = *token->value == 'T' ? "" : nullptr;
                    break;
                }
                case tVariable:
                {
                    ++token;
                    t2->type = tnVariable;
                    switch (token->type)
                    {
                        case tCall:
                        {
                            t2->value = nullptr;
                            break;
                        }
                        case tIdentity:
                        {
                            t2->value = strdup(token->value);
                            if (!t2->value)
                            {
                                free(t0->value);
                                free(t0);
                                free(t1);
                                free(t2);
                                return nullptr;
                            }
                            break;
                        }
                        default:
                        {
                            err(ERR_MSG_SYNTAX, "Call or Identity", tokentype_to_str(token->type));
                            free(t0->value);
                            free(t0);
                            free(t1);
                            free(t2);
                            return nullptr;
                        }
                    }
                    break;
                }
                default:
                {
                    err(ERR_MSG_SYNTAX, "Constant or Variable", tokentype_to_str(token->type));
                    free(t0->value);
                    free(t0);
                    free(t1);
                    free(t2->value);
                    free(t2);
                    return nullptr;
                }
            }
            TreeNode **const t3 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t3)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free(t2->value);
                free(t2);
                return nullptr;
            }
            t3[0] = eoc;
            t2->child = t3;
            ++token;
            TreeNode *const t4 = block();
            if (!t4)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free(t2->value);
                free(t2);
                free(t3);
                return nullptr;
            }
            TreeNode *const t5 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t5)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free(t2->value);
                free(t2);
                free(t3);
                free_tree(t4);
                return nullptr;
            }
            t5->type = tnAssignment;
            t5->value = nullptr;
            TreeNode **const t6 = (TreeNode **const)(alloc(4, sizeof(TreeNode *), false));
            if (!t6)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free(t2->value);
                free(t2);
                free(t3);
                free_tree(t4);
                free(t5);
                return nullptr;
            }
            t6[0] = t0;
            t6[1] = t2;
            t6[2] = t4;
            t6[3] = eoc;
            t5->child = t6;
            return t5;
        }
        case tBlockLeft:
        {
            ++token;
            TreeNode *const t0 = block();
            if (!t0)
            {
                return nullptr;
            }
            if (token->type != tBlockRight)
            {
                err(ERR_MSG_SYNTAX, "BlockRight", tokentype_to_str(token->type));
                return nullptr;
            }
            ++token;
            TreeNode *const t1 = block();
            if (!t1)
            {
                free_tree(t0);
                return nullptr;
            }
            TreeNode *const t2 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t2)
            {
                free_tree(t0);
                free(t1);
                return nullptr;
            }
            t2->type = tnBlock;
            t2->value = nullptr;
            TreeNode **const t3 = (TreeNode **const)(alloc(3, sizeof(TreeNode *), false));
            if (!t3)
            {
                free_tree(t0);
                free(t1);
                free(t2);
                return nullptr;
            }
            t3[0] = t0;
            t3[1] = t1;
            t3[2] = eoc;
            t2->child = t3;
            return t2;
        }
        case tBlockRight:
        case tCommentRight:
        {
            TreeNode *const t0 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t0)
            {
                return nullptr;
            }
            t0->type = tnBlock;
            t0->value = nullptr;
            TreeNode **const t1 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t1)
            {
                free(t0);
                return nullptr;
            }
            t1[0] = eoc;
            t0->child = t1;
            return t0;
        }
        case tCall:
        {
            ++token;
            TreeNode *const t0 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t0)
            {
                return nullptr;
            }
            t0->type = tnIdentity;
            switch (token->type)
            {
                case tIdentity:
                {
                    t0->value = strdup(token->value);
                    if (!t0->value)
                    {
                        free(t0);
                        err(ERR_MSG_STRDUP, token->value);
                        return nullptr;
                    }
                    break;
                }
                case tVariable:
                {
                    t0->value = nullptr;
                    break;
                }
                default:
                {
                    err(ERR_MSG_SYNTAX, "Identity", tokentype_to_str(token->type));
                    return nullptr;
                }
            }
            TreeNode **const t1 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t1)
            {
                free(t0->value);
                free(t0);
                return nullptr;
            }
            t1[0] = eoc;
            t0->child = t1;
            ++token;
            TreeNode *const t2 = block();
            if (!t2)
            {
                free(t0->value);
                free(t0);
                free(t1);
                return nullptr;
            }
            TreeNode *const t3 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t3)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                return nullptr;
            }
            t3->type = tnCall;
            t3->value = nullptr;
            TreeNode **const t4 = (TreeNode **const)(alloc(3, sizeof(TreeNode *), false));
            if (!t4)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free(t3);
                return nullptr;
            }
            t4[0] = t0;
            t4[1] = t2;
            t4[2] = eoc;
            t3->child = t4;
            return t3;
        }
        case tCommentLeft:
        {
            ++token;
            free_tree(block());
            if (token->type != tCommentRight)
            {
                err(ERR_MSG_SYNTAX, "CommentRight", tokentype_to_str(token->type));
                return nullptr;
            }
            ++token;
            return block();
        }
        case tConditional:
        {
            ++token;
            TreeNode *const t0 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t0)
            {
                return nullptr;
            }
            switch (token->type)
            {
                case tConstant:
                {
                    ++token;
                    if (token->type != tIdentity || (strcmp(token->value, "F") && strcmp(token->value, "T")))
                    {
                        err(ERR_MSG_SYNTAX, "Identity(F) or Identity(T)", tokentype_to_str(token->type));
                        free(t0);
                        return nullptr;
                    }
                    t0->type = tnValue;
                    t0->value = *token->value == 'T' ? "" : nullptr;
                    break;
                }
                case tVariable:
                {
                    ++token;
                    t0->type = tnVariable;
                    switch (token->type)
                    {
                        case tCall:
                        {
                            t0->value = nullptr;
                            break;
                        }
                        case tIdentity:
                        {
                            t0->value = strdup(token->value);
                            if (!t0->value)
                            {
                                free(t0);
                                return nullptr;
                            }
                            break;
                        }
                        default:
                        {
                            err(ERR_MSG_SYNTAX, "Call or Identity", tokentype_to_str(token->type));
                            free(t0);
                            return nullptr;
                        }
                    }
                    break;
                }
                default:
                {
                    err(ERR_MSG_SYNTAX, "Constant or Variable", tokentype_to_str(token->type));
                    return nullptr;
                }
            }
            TreeNode **const t1 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t1)
            {
                free(t0->value);
                free(t0);
                return nullptr;
            }
            t1[0] = eoc;
            t0->child = t1;
            ++token;
            if (token->type != tBlockLeft)
            {
                free(t0->value);
                free(t0);
                free(t1);
                err(ERR_MSG_SYNTAX, "BlockLeft", tokentype_to_str(token->type));
                return nullptr;
            }
            ++token;
            TreeNode *const t2 = block();
            if (!t2)
            {
                free(t0->value);
                free(t0);
                free(t1);
                return nullptr;
            }
            if (token->type != tBlockRight)
            {
                err(ERR_MSG_SYNTAX, "BlockRight", tokentype_to_str(token->type));
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                return nullptr;
            }
            ++token;
            if (token->type != tBlockLeft)
            {
                err(ERR_MSG_SYNTAX, "BlockLeft", tokentype_to_str(token->type));
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                return nullptr;
            }
            ++token;
            TreeNode *const t3 = block();
            if (!t3)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                return nullptr;
            }
            if (token->type != tBlockRight)
            {
                err(ERR_MSG_SYNTAX, "BlockRight", tokentype_to_str(token->type));
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free_tree(t3);
                return nullptr;
            }
            ++token;
            TreeNode *const t4 = block();
            if (!t4)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free_tree(t3);
                return nullptr;
            }
            TreeNode *const t5 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t5)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free_tree(t3);
                free_tree(t4);
                return nullptr;
            }
            t5->type = tnConditional;
            t5->value = nullptr;
            TreeNode **const t6 = (TreeNode **const)(alloc(5, sizeof(TreeNode *), false));
            if (!t6)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free_tree(t3);
                free_tree(t4);
                free(t5);
                return nullptr;
            }
            t6[0] = t0;
            t6[1] = t2;
            t6[2] = t3;
            t6[3] = t4;
            t6[4] = eoc;
            t5->child = t6;
            return t5;
        }
        case tDeclaration:
        {
            ++token;
            TreeNode *const t0 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t0)
            {
                return nullptr;
            }
            t0->type = tnIdentity;
            t0->value = strdup(token->value);
            if (!t0->value)
            {
                free(t0);
                err(ERR_MSG_STRDUP, token->value);
                return nullptr;
            }
            TreeNode **const t1 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t1)
            {
                free(t0->value);
                free(t0);
                return nullptr;
            }
            t1[0] = eoc;
            t0->child = t1;
            ++token;
            TreeNode *const t2 = block();
            if (!t2)
            {
                free(t0->value);
                free(t0);
                free(t1);
                return nullptr;
            }
            TreeNode *const t3 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t3)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                return nullptr;
            }
            t3->type = tnDeclaration;
            t3->value = nullptr;
            TreeNode **const t4 = (TreeNode **const)(alloc(3, sizeof(TreeNode *), false));
            if (!t4)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free(t3);
                return nullptr;
            }
            t4[0] = t0;
            t4[1] = t2;
            t4[2] = eoc;
            t3->child = t4;
            return t3;
        }
        case tIdentity:
        {
            TreeNode *const t0 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t0)
            {
                return nullptr;
            }
            t0->type = tnIdentity;
            t0->value = strdup(token->value);
            if (!t0->value)
            {
                free(t0);
                err(ERR_MSG_STRDUP, token->value);
                return nullptr;
            }
            TreeNode **const t1 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t1)
            {
                free(t0->value);
                free(t0);
                return nullptr;
            }
            t1[0] = eoc;
            t0->child = t1;
            ++token;
            TreeNode *const t2 = block();
            if (!t2)
            {
                free(t0->value);
                free(t0);
                free(t1);
                return nullptr;
            }
            TreeNode *const t3 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t3)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                return nullptr;
            }
            t3->type = tnPrint;
            t3->value = nullptr;
            TreeNode **const t4 = (TreeNode **const)(alloc(3, sizeof(TreeNode *), false));
            if (!t4)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free(t3);
                return nullptr;
            }
            t4[0] = t0;
            t4[1] = t2;
            t4[2] = eoc;
            t3->child = t4;
            return t3;
        }
        default:
        {
            err(ERR_MSG_SYNTAX, "Assignment, BlockLeft, Call, Conditional, Declaration, or Identity", tokentype_to_str(token->type));
            return nullptr;
        }
    }
}

static TreeNode *global()
{
    /*
        Global => Identity ( Block ) Global | nul
    */
    switch (token->type)
    {
        case tEOT:
        {
            TreeNode *const t0 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t0)
            {
                return nullptr;
            }
            t0->type = tnGlobal;
            t0->value = nullptr;
            TreeNode **const t1 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t1)
            {
                free(t0);
                return nullptr;
            }
            t1[0] = eoc;
            t0->child = t1;
            return t0;
        }
        case tIdentity:
        {
            TreeNode *const t0 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t0)
            {
                return nullptr;
            }
            t0->type = tnIdentity;
            t0->value = strdup(token->value);
            if (!t0->value)
            {
                free(t0);
                err(ERR_MSG_STRDUP, token->value);
                return nullptr;
            }
            TreeNode **const t1 = (TreeNode **const)(alloc(1, sizeof(TreeNode *), false));
            if (!t1)
            {
                free(t0->value);
                free(t0);
                return nullptr;
            }
            t1[0] = eoc;
            t0->child = t1;
            ++token;
            if (token->type != tBlockLeft)
            {
                err(ERR_MSG_SYNTAX, "BlockLeft", tokentype_to_str(token->type));
                free(t0->value);
                free(t0);
                free(t1);
                return nullptr;
            }
            ++token;
            TreeNode *const t2 = block();
            if (!t2)
            {
                free(t0->value);
                free(t0);
                free(t1);
                return nullptr;
            }
            if (token->type != tBlockRight)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                err(ERR_MSG_SYNTAX, "BlockRight", tokentype_to_str(token->type));
                return nullptr;
            }
            ++token;
            TreeNode *const t3 = global();
            if (!t3)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                return nullptr;
            }
            TreeNode *const t4 = (TreeNode *const)(alloc(1, sizeof(TreeNode), false));
            if (!t4)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free_tree(t3);
                return nullptr;
            }
            t4->type = tnGlobal;
            t4->value = nullptr;
            TreeNode **const t5 = (TreeNode **const)(alloc(4, sizeof(TreeNode *), false));
            if (!t5)
            {
                free(t0->value);
                free(t0);
                free(t1);
                free_tree(t2);
                free_tree(t3);
                free(t4);
                return nullptr;
            }
            t5[0] = t0;
            t5[1] = t2;
            t5[2] = t3;
            t5[3] = eoc;
            t4->child = t5;
            return t4;
        }
        default:
        {
            err(ERR_MSG_SYNTAX, "EOT or Identity", tokentype_to_str(token->type));
            return nullptr;
        }
    }
}

TreeNode *treeize(const Token *t)
{
    token = t;
    eoc = (TreeNode *)(alloc(1, sizeof(TreeNode), false));
    if (!eoc)
    {
        return nullptr;
    }
    eoc->type = tnEOC;
    eoc->value = nullptr;
    eoc->child = nullptr;
    TreeNode *const t0 = global();
    if (!t0)
    {
        free(eoc);
        return nullptr;
    }
    return t0;
}
