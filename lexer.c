#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

static const char *keywords[MAX_KEYWORDS] = 
{
    "int", "float", "return", "if", "else", "while", "for", "do", "break",
    "continue", "char", "double", "void", "switch", "case", "default",
    "const", "static", "sizeof", "struct"
};

static const char *operators = "+-*/%=!<>|&";
static const char *specialCharacters = ",;{}()[]";

static FILE *sourceFile = NULL;

void initializeLexer(const char *filename)
{
    sourceFile = fopen(filename, "r");
    if (sourceFile == NULL)
    {
        printf("Open   : %s : Failed\n", filename);
        exit(1);
    }

    printf("Open   : %s : Success\n", filename);
    printf("Parsing : %s : Started\n\n", filename);
}

int isKeyword(const char *str)
{
    for (int i = 0; i < MAX_KEYWORDS; i++)
    {
        if (keywords[i] == NULL)
            break;
        if (strcmp(str, keywords[i]) == 0)
            return 1;
    }
    return 0;
}

int isOperator(const char *str)
{
    if (str == NULL || str[0] == '\0')
        return 0;

    if (strlen(str) != 1)
        return 0;

    return (strchr(operators, str[0]) != NULL);
}

int isSpecialCharacter(char ch)
{
    return (strchr(specialCharacters, ch) != NULL);
}

int isConstant(const char *str)
{
    if (str == NULL || str[0] == '\0')
        return 0;

    int len = (int)strlen(str);

    // String literal: "...." 
    if (len >= 2 && str[0] == '"' && str[len - 1] == '"')
        return 1;

    // Char literal: 'a' or '\n' (very simple check) 
    if (len >= 3 && str[0] == '\'' && str[len - 1] == '\'')
        return 1;

    //Numeric literal: int / float (with at most one '.') 
    int i = 0;
    int dotCount = 0;

    if (str[0] == '+' || str[0] == '-')
        i++;

    if (i >= len)
        return 0;

    for (; i < len; i++)
    {
        unsigned char c = (unsigned char)str[i];
        if (c == '.')
        {
            dotCount++;
            if (dotCount > 1)
                return 0;
        }
        else if (!isdigit(c))
        {
            return 0;
        }
    }
    return 1;
}

int isIdentifier(const char *str)
{
    if (str == NULL || str[0] == '\0')
        return 0;

    unsigned char c0 = (unsigned char)str[0];
    if (!(isalpha(c0) || c0 == '_'))
        return 0;

    for (int i = 1; str[i] != '\0'; i++)
    {
        unsigned char c = (unsigned char)str[i];
        if (!(isalnum(c) || c == '_'))
            return 0;
    }

    // identifiers cannot be keywords 
    if (isKeyword(str))
        return 0;

    return 1;
}

void categorizeToken(Token *token)
{
    if (token->lexeme[0] == '\0')
    {
        token->type = UNKNOWN;
        return;
    }

    if (isKeyword(token->lexeme))
        token->type = KEYWORD;
    else if (isConstant(token->lexeme))
        token->type = CONSTANT;
    else if (isIdentifier(token->lexeme))
        token->type = IDENTIFIER;
    else if (isOperator(token->lexeme))
        token->type = OPERATOR;
    else if (strlen(token->lexeme) == 1 &&
             isSpecialCharacter(token->lexeme[0]))
        token->type = SPECIAL_CHARACTER;
    else
        token->type = UNKNOWN;
}

Token getNextToken()
{
    Token token;
    token.lexeme[0] = '\0';
    token.type = UNKNOWN;

    if (sourceFile == NULL)
        return token;

    int c;

    //Skip whitespace 
    do
    {
        c = fgetc(sourceFile);
        if (c == EOF)
        {
            return token;
        }
    } while (isspace((unsigned char)c));

    int idx = 0;

    //Identifier or keyword 
    if (isalpha((unsigned char)c) || c == '_')
    {
        token.lexeme[idx++] = (char)c;
        while (1)
        {
            int next = fgetc(sourceFile);
            if (next == EOF)
                break;

            if (isalnum((unsigned char)next) || next == '_')
            {
                if (idx < MAX_TOKEN_SIZE - 1)
                    token.lexeme[idx++] = (char)next;
            }
            else
            {
                ungetc(next, sourceFile);
                break;
            }
        }
        token.lexeme[idx] = '\0';
        categorizeToken(&token);
        return token;
    }

    //Numeric constant 
    if (isdigit((unsigned char)c))
    {
        int dotCount = 0;
        token.lexeme[idx++] = (char)c;

        while (1)
        {
            int next = fgetc(sourceFile);
            if (next == EOF)
                break;

            if (isdigit((unsigned char)next))
            {
                if (idx < MAX_TOKEN_SIZE - 1)
                    token.lexeme[idx++] = (char)next;
            }
            else if (next == '.' && dotCount == 0)
            {
                dotCount++;
                if (idx < MAX_TOKEN_SIZE - 1)
                    token.lexeme[idx++] = (char)next;
            }
            else
            {
                ungetc(next, sourceFile);
                break;
            }
        }

        token.lexeme[idx] = '\0';
        categorizeToken(&token);
        return token;
    }

    //String literal "..." 
    if (c == '"')
    {
        token.lexeme[idx++] = (char)c; //starting with quote 

        while (1)
        {
            int next = fgetc(sourceFile);
            if (next == EOF)
                break;

            if (idx < MAX_TOKEN_SIZE - 1)
                token.lexeme[idx++] = (char)next;

            if (next == '"')
                break;
        }
        token.lexeme[idx] = '\0';
        categorizeToken(&token);
        return token;
    }

    // Char literal 'a' / '\n' (very basic) 
    if (c == '\'')
    {
        token.lexeme[idx++] = (char)c; //starting quote 

        while (1)
        {
            int next = fgetc(sourceFile);
            if (next == EOF)
                break;

            if (idx < MAX_TOKEN_SIZE - 1)
                token.lexeme[idx++] = (char)next;

            if (next == '\'')
                break;
        }
        token.lexeme[idx] = '\0';
        categorizeToken(&token);
        return token;
    }

    // Single-character operator / special / unknown 
    token.lexeme[0] = (char)c;
    token.lexeme[1] = '\0';
    categorizeToken(&token);
    return token;
}