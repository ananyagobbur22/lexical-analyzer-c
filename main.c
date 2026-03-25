#include <stdio.h>
#include "lexer.h"

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: ./lexical_analyser <.c file>\n");
        return 1;
    }

    initializeLexer(argv[1]);

    Token token;

    while (1)
    {
        token = getNextToken();

        //End of file (UNKNOWN with empty lexeme) 
        if (token.type == UNKNOWN && token.lexeme[0] == '\0')
            break;

        switch (token.type)
        {
            case KEYWORD:
                printf("Keyword   : %s\n", token.lexeme);
                break;

            case IDENTIFIER:
                printf("Identifier: %s\n", token.lexeme);
                break;

            case CONSTANT:
                printf("Literal   : %s\n", token.lexeme);
                break;

            case OPERATOR:
            case SPECIAL_CHARACTER:
                printf("Operator  : %s\n", token.lexeme);
                break;

            default:
                break;
        }
    }

    printf("\nParsing : %s : Done\n", argv[1]);
    return 0;
}