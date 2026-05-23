#include "assembler.c"

int main(const int argc, const char *argv[])
{
    if (argc != 3)
    {
        err(ERR_MSG_ARGC, argc);
        return 1;
    }
    FILE *const sf = fopen(argv[1], "r");
    if (!sf)
    {
        err(ERR_MSG_FOPEN, argv[1]);
        return 1;
    }
    FILE *const df = fopen(argv[2], "w+");
    if (!df)
    {
        if (close(argv[1], sf))
        {
            return 1;
        }
        err(ERR_MSG_FOPEN, argv[2]);
        return 1;
    }
    print(stdout, "Tokenizer:\n");
    Token *const tkn = tokenize(sf);
    if (close(argv[1], sf))
    {
        close(argv[2], df);
        return 1;
    }
    if (!tkn)
    {
        close(argv[2], df);
        return 1;
    }
    print_token(tkn);
    print(stdout, "Treeizer:\n");
    TreeNode *const tree = treeize(tkn);
    free_token(tkn);
    if (!tree)
    {
        close(argv[2], df);
        return 1;
    }
    print_tree(tree, 0);
    print(stdout, "Assembler:\n");
    const bool v = assemble(tree, df, argv[2]);
    free_tree(tree);
    free(eoc);
    if (v)
    {
        close(argv[2], df);
        return 1;
    }
    rewind(df);
    for (int c; (c = fgetc(df)) != EOF;)
    {
        print(stdout, "%c", c);
    }
    if (close(argv[2], df))
    {
        return 1;
    }
    return 0;
}
