#include "errors.h"

typedef enum _TokenType
{
    tAddress,
    tAssignment,
    tBlockLeft,
    tBlockRight,
    tCall,
    tCommentLeft,
    tCommentRight,
    tConditional,
    tConstant,
    tDeclaration,
    tEOT,
    tIdentity,
    tVariable,
} TokenType;

char *tokentype_to_str(const TokenType tt)
{
    switch (tt)
    {
        case tAddress:
        {
            return "Address";
        }
        case tAssignment:
        {
            return "Assignment";
        }
        case tBlockLeft:
        {
            return "BlockLeft";
        }
        case tBlockRight:
        {
            return "BlockRight";
        }
        case tCall:
        {
            return "Call";
        }
        case tCommentLeft:
        {
            return "CommentLeft";
        }
        case tCommentRight:
        {
            return "CommentRight";
        }
        case tConditional:
        {
            return "Conditional";
        }
        case tConstant:
        {
            return "Constant";
        }
        case tDeclaration:
        {
            return "Declaration";
        }
        case tEOT:
        {
            return "EOT";
        }
        case tIdentity:
        {
            return "Identity";
        }
        case tVariable:
        {
            return "Variable";
        }
    }
    return nullptr;
}

/*
    If no extra value, value is nullptr.
*/
typedef struct _Token
{
    TokenType type;
    char *value;
} Token;

void print_token(const Token *token)
{
    for (; token->type != tEOT; ++token)
    {
        print(stdout, "%s", tokentype_to_str(token->type));
        if (token->value)
        {
            print(stdout, "(\"%s\")", token->value);
        }
        print(stdout, "\n");
    }
}

void free_token(Token *token)
{
    for (int i = 0; token[i].type != tEOT; ++i)
    {
        if (token[i].value)
        {
            free(token[i].value);
        }
    }
    free(token);
}

/*
    Requires non-nullptr srcf.
    The callee must free the return value.
*/
Token *tokenize(FILE *const srcf)
{
    /*
        s is the state in the state machine.
        s = false   =>  default state
        s = true    =>  reading identity
    */
    bool state = false;
    size_t tsize = 0;
    size_t tcap = 1;
    Token *const tkn = (Token *const)(alloc(tcap, sizeof(Token), false));
    if (!tkn)
    {
        return nullptr;
    }
    size_t ssize = 1;
    size_t scap = 4;
    char *str = (char *)(alloc(scap, sizeof(char), false));
    if (!str)
    {
        free(tkn);
        return nullptr;
    }
    for (int c; (c = fgetc(srcf)) != EOF;)
    {
        if (c <= ' ')
        {
            if (state)
            {
                if (reserve((void **)(&tkn), tsize, &tcap, sizeof(Token), true))
                {
                    free(tkn);
                    free(str);
                    return nullptr;
                }
                tkn[tsize].type = tIdentity;
                tkn[tsize].value = str;
                ++tsize;
                ssize = 1;
                scap = 4;
                str = (char *)(alloc(scap, sizeof(char), false));
                if (!str)
                {
                    free(tkn);
                    return nullptr;
                }
                str[0] = '\0';
            }
            state = false;
            continue;
        }
        switch (c)
        {
            case '`':
            case ':':
            case '(':
            case ')':
            case '!':
            case '{':
            case '}':
            case '?':
            case '#':
            case '$':
            case '.':
            {
                if (state)
                {
                    if (reserve((void **)(&tkn), tsize, &tcap, sizeof(Token), true))
                    {
                        free(tkn);
                        free(str);
                        return nullptr;
                    }
                    tkn[tsize].type = tIdentity;
                    tkn[tsize].value = str;
                    ++tsize;
                    ssize = 1;
                    scap = 4;
                    str = (char *)(alloc(scap, sizeof(char), false));
                    if (!str)
                    {
                        free(tkn);
                        return nullptr;
                    }
                    str[0] = '\0';
                }
                if (reserve((void **)(&tkn), tsize, &tcap, sizeof(Token), true))
                {
                    free(tkn);
                    free(str);
                    return nullptr;
                }
                switch (c)
                {
                    case '`':
                    {
                        tkn[tsize].type = tAddress;
                        break;
                    }
                    case ':':
                    {
                        tkn[tsize].type = tAssignment;
                        break;
                    }
                    case '(':
                    {
                        tkn[tsize].type = tBlockLeft;
                        break;
                    }
                    case ')':
                    {
                        tkn[tsize].type = tBlockRight;
                        break;
                    }
                    case '!':
                    {
                        tkn[tsize].type = tCall;
                        break;
                    }
                    case '{':
                    {
                        tkn[tsize].type = tCommentLeft;
                        break;
                    }
                    case '}':
                    {
                        tkn[tsize].type = tCommentRight;
                        break;
                    }
                    case '?':
                    {
                        tkn[tsize].type = tConditional;
                        break;
                    }
                    case '#':
                    {
                        tkn[tsize].type = tConstant;
                        break;
                    }
                    case '$':
                    {
                        tkn[tsize].type = tDeclaration;
                        break;
                    }
                    case '.':
                    {
                        tkn[tsize].type = tVariable;
                        break;
                    }
                    default:
                    {
                        /*
                            Impossible.
                        */
                    }
                }
                tkn[tsize].value = nullptr;
                ++tsize;
                state = false;
                break;
            }
            default:
            {
                if (state)
                {
                    if (reserve((void **)(&str), ssize, &scap, sizeof(char), true))
                    {
                        free(tkn);
                        free(str);
                        return nullptr;
                    }
                    str[ssize - 1] = (char)(c);
                    str[ssize] = '\0';
                    ++ssize;
                }
                else
                {
                    ssize = 2;
                    str[0] = (char)(c);
                    str[1] = '\0';
                    state = true;
                }
            }
        }
    }
    if (state)
    {
        if (reserve((void **)(&tkn), tsize, &tcap, sizeof(Token), true))
        {
            free(tkn);
            free(str);
            return nullptr;
        }
        tkn[tsize].type = tIdentity;
        tkn[tsize].value = str;
        ++tsize;
    }
    else
    {
        if (str)
        {
            free(str);
        }
    }
    if (reserve((void **)(&tkn), tsize, &tcap, sizeof(Token), false))
    {
        free(tkn);
        free(str);
        return nullptr;
    }
    tkn[tsize].type = tEOT;
    tkn[tsize].value = nullptr;
    return tkn;
}
