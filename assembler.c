#include "hash.h"
#include "treeizer.c"

FILE *dstf;
const char *dstn;
int tagidx;

static bool data(const TreeNode *const tree, const char *const fn)
{
    switch (tree->type)
    {
        case tnAssignment:
        {
            return data(tree->child[2], fn);
        }
        case tnBlock:
        {
            return tree->child[0]->type != tnEOC
                && (data(tree->child[0], fn)
                || data(tree->child[1], fn));
        }
        case tnCall:
        {
            return tree->child[0]->type != tnEOC
                && data(tree->child[1], fn);
        }
        case tnConditional:
        {
            return data(tree->child[1], fn)
                || data(tree->child[2], fn)
                || data(tree->child[3], fn);
        }
        case tnDeclaration:
        {
            return data(tree->child[1], fn);
        }
        case tnGlobal:
        {
            return tree->child[0]->type != tnEOC
                && ((tagidx = 0, data(tree->child[1], tree->child[0]->value))
                || data(tree->child[2], nullptr));
        }
        case tnPrint:
        {
            print(dstf, "_$%s%d:\n    .asciz \"%s\\n\"\n_$$%s%d:\n", fn, tagidx, tree->child[0]->value, fn, tagidx);
            ++tagidx;
            return data(tree->child[1], fn);
        }
        default:
        {
            /*
                Impossible.
            */
        }
    }
    return true;
}

static size_t stkalc(const TreeNode *const tree, const char *const fn)
{
    return tree->type == tnDeclaration ? 1 + stkalc(tree->child[1], fn) : 0;
}

HashTable *var;
size_t stksum;
size_t brcidx;

static bool code(const TreeNode *const tree, const char *const fn)
{
    switch (tree->type)
    {
        case tnAssignment:
        {
            HashValueType v;
            if (tree->child[0]->value && *tree->child[0]->value && hash_query(var, tree->child[0]->value, &v))
            {
                err(ERR_MSG_VAR, tree->child[0]->value);
                return true;
            }
            if (tree->child[1]->type == tnAddress)
            {
                print(dstf, "    movq $_");
                for (size_t i = 0; tree->child[1]->value[i]; ++i)
                {
                    print(dstf, "%02X", tree->child[1]->value[i]);
                }
                print(dstf, ", %%r12\n");
            }
            else if (tree->child[1]->type == tnValue)
            {
                if (tree->child[0]->value)
                {
                    print(dstf, "    movb $%c, -%llu(%%rbp)\n", '0' + (bool)(tree->child[1]->value), v);
                }
                else
                {
                    print(dstf, "    movq $%c, %%rbx\n", '0' + (bool)(tree->child[1]->value));
                }
            }
            else if (tree->child[1]->type == tnVariable)
            {
                if (tree->child[1]->value)
                {
                    HashValueType t;
                    if (hash_query(var, tree->child[1]->value, &t))
                    {
                        err(ERR_MSG_VAR, tree->child[1]->value);
                        return true;
                    }
                    print(dstf, "    movb -%llu(%%rbp), %%al\n", t);
                }
                else
                {
                    print(dstf, "    movb %%bl, %%al\n");
                }
                if (tree->child[0]->value)
                {
                    print(dstf, "    movb %%al, -%llu(%%rbp)\n", v);
                }
                else
                {
                    print(dstf, "    xor %%rbx, %%rbx\n    movb %%al, %%bl\n");
                }
            }
            return code(tree->child[2], fn);
        }
        case tnBlock:
        {
            return tree->child[0]->type != tnEOC
                && (code(tree->child[0], fn)
                || code(tree->child[1], fn));
        }
        case tnCall:
        {
            if (tree->child[0]->value)
            {
                print(dstf, "    call _");
                for (size_t i = 0; tree->child[0]->value[i]; ++i)
                {
                    print(dstf, "%02X", tree->child[0]->value[i]);
                }
                print(dstf, "\n");
            }
            else
            {
                print(dstf, "    call *%%r12\n");
            }
            return code(tree->child[1], fn);
        }
        case tnConditional:
        {
            if (tree->child[0]->type == tnValue)
            {
                print(dstf, "    movb $%c, %%al\n    test %%al, %%al\n    jz _$$$_%zu\n", tree->child[0]->value ? '1' : '0', brcidx);
            }
            else if (tree->child[0]->type == tnVariable)
            {
                if (tree->child[0]->value)
                {
                    HashValueType v;
                    if (hash_query(var, tree->child[0]->value, &v))
                    {
                        err(ERR_MSG_VAR, tree->child[0]->value);
                        return true;
                    }
                    print(dstf, "    movb -%llu(%%rbp), %%al\n", v);
                }
                else
                {
                    print(dstf, "    movb %%bl, %%al\n");
                }
                print(dstf, "    test %%al, %%al\n    jz _$$$_");
                for (size_t i = 0; fn[i]; ++i)
                {
                    print(dstf, "%02X", fn[i]);
                }
                print(dstf, "%zu\n", brcidx);
            }
            if (code(tree->child[1], fn))
            {
                return true;
            }
            print(dstf, "    jmp _$$$$_");
            for (size_t i = 0; fn[i]; ++i)
            {
                print(dstf, "%02X", fn[i]);
            }
            print(dstf, "%zu\n_$$$_", brcidx);
            for (size_t i = 0; fn[i]; ++i)
            {
                print(dstf, "%02X", fn[i]);
            }
            print(dstf, "%zu:\n", brcidx);
            if (code(tree->child[2], fn))
            {
                return true;
            }
            print(dstf, "_$$$$_");
            for (size_t i = 0; fn[i]; ++i)
            {
                print(dstf, "%02X", fn[i]);
            }
            print(dstf, "%zu:\n", brcidx);
            ++brcidx;
            return code(tree->child[3], fn);
        }
        case tnDeclaration:
        {
            HashKeyType del = tree->child[0]->value, add = nullptr;
            HashValueType addv = 0;
            if (!hash_query(var, tree->child[0]->value, &addv))
            {
                add = tree->child[0]->value;
                if (hash_remove(var, tree->child[0]->value))
                {
                    return true;
                }
            }
            print(dstf, "    movb $0, -%zu(%%rbp)\n", stksum);
            return hash_insert(var, tree->child[0]->value, stksum++)
                || code(tree->child[1], fn)
                || hash_remove(var, del)
                || (add && hash_insert(var, add, addv));
        }
        case tnPrint:
        {
            print(dstf, "    movq $1, %%rax\n    movq $(_$$%s%d - _$%s%d), %%rdx\n    leaq _$%s%d(%%rip), %%rsi\n    syscall\n", fn, tagidx, fn, tagidx, fn, tagidx);
            ++tagidx;
            return code(tree->child[1], fn);
        }
        default:
        {
            /*
                Impossible.
            */
        }
    }
    return true;
}

static bool func(const TreeNode *const tree)
{
    if (tree->child[0]->type == tnEOC)
    {
        return false;
    }
    print(dstf, ".type _");
    for (size_t i = 0; tree->child[0]->value[i]; ++i)
    {
        print(dstf, "%02X", tree->child[0]->value[i]);
    }
    print(dstf, ", @function\n_");
    for (size_t i = 0; tree->child[0]->value[i]; ++i)
    {
        print(dstf, "%02X", tree->child[0]->value[i]);
    }
    print(dstf, ":\n    pushq %%rbp\n    movq %%rsp, %%rbp\n    subq $%zu, %%rsp\n    movq $1, %%rdi\n", (stkalc(tree, tree->child[0]->value) + 23) & 0xFFFFFFF0);
    tagidx = 0;
    stksum = 8;
    brcidx = 0;
    if (code(tree->child[1], tree->child[0]->value))
    {
        return true;
    }
    print(dstf, "    leave\n    ret\n");
    return func(tree->child[2]);
}

bool assemble(const TreeNode *const tree, FILE *const df, const char *const dn)
{
    dstf = df;
    dstn = dn;
    print(dstf, ".section .data\n");
    if (data(tree, nullptr))
    {
        return true;
    }
    var = (HashTable *)(alloc(1, sizeof(HashTable), false));
    if (hash_init(var))
    {
        free(var);
        return true;
    }
    print(dstf, ".section .text\n");
    tagidx = 0;
    if (func(tree))
    {
        hash_free(var);
        return true;
    }
    print(dstf, ".globl main\nmain:\n    pushq %%rbp\n    movq %%rsp, %%rbp\n    call _5F\n    movl %%ebx, %%eax\n    popq %%rbp\n    ret\n.section .note.GNU-stack,\"\",@progbits\n");
    hash_free(var);
    return false;
}
