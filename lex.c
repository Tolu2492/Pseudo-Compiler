
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_ID_LEN 11
#define MAX_DIGIT_LEN 5

typedef enum {
    skipsym = 1, // Skip / ignore token
    identsym = 2, // Identifier
    numbersym = 3, // Number
    //SPECIAL SYMBOLS
    plussym = 4, // +
    minussym = 5, // -
    multsym = 6, // *
    slashsym = 7, // /
    eqsym = 8, // =
    neqsym = 9, // <>
    lessym = 10, // <
    leqsym = 11, // <=
    gtrsym = 12, // >
    geqsym = 13, // >=
    lparentsym = 14, // (
    rparentsym = 15, // )
    commasym = 16, // ,
    semicolonsym = 17, // ;
    periodsym = 18, // .
    becomessym = 19, // :=
    //RESERVED WORDS
    beginsym = 20, // begin
    endsym = 21, // end
    ifsym = 22, // if
    fisym = 23, // fi
    thensym = 24, // then
    whilesym = 25, // while
    dosym = 26, // do
    callsym = 27, // call
    constsym = 28, // const
    varsym = 29, // var
    procsym = 30, // procedure
    writesym = 31, // write
    readsym = 32, // read
    elsesym = 33, // else
    evensym = 34// even
} TokenType;
//function to setup and print lexeme, token type, and print token list
void lexemeTable(char *sourceCode, int sourceSize) {
    //buffer used to store Identifier / Number
    char numIDBuffer[10 * MAX_ID_LEN + 1];
    //used to count have many tokens were made.
    int tokenCounter = 0;

    //array of pointers to store lexeme
    char **lexeme = malloc(sizeof(char *) * sourceSize);
    //array to store token type numbers
    int *tokenType = malloc(sizeof(int) * sourceSize);
    //made space for all lexeme store
    for (int j = 0; j < sourceSize; j++) {
        //made 5 times as large in case an identifier exceedes MAX_ID_LEN it can still be stored
        lexeme[j] = malloc(sizeof(char) * (5 * MAX_ID_LEN + 1));
    }
    
    //loops until the end of the sourceCode
    for (int i = 0; i < sourceSize && sourceCode[i] != '\0'; i++) {
        //stores the current character and the next character of the source code
        char currChar = sourceCode[i];
        char nextChar = sourceCode[i + 1];

        //if end of file break
        if (currChar == '\0'){
            break;
        }
        //switch cases for curr char
        switch (currChar) {
            //skips whitespace / invisible chars / comments
            case ' ':
            case '\t':
            case '\n':
            case '\r':
                continue;

            case '/':
                if (nextChar == '*') {
                    //skips / and *
                    i += 2;
                    //while end delimiter is not in sight
                    while (sourceCode[i] && !(sourceCode[i] == '*' && sourceCode[i + 1] == '/')) {
                        //keep incrementing forward
                        i++;
                    }
                    //add by one to get past * to /
                    if (sourceCode[i]){
                        i++;
                    }
                    //continue to get to next token
                    continue;
                } 
                //...its just a regular slashsym
                else {
                    //copy the symbol into the lexeme
                    strcpy(lexeme[tokenCounter], "/");
                    //get the token value
                    tokenType[tokenCounter] = slashsym;
                    //increment the counter
                    tokenCounter++;
                }
                break;
            //RESERVED SYMBOL CASES
            case '+':
                strcpy(lexeme[tokenCounter], "+");
                tokenType[tokenCounter] = plussym;
                tokenCounter++;
                break;
            case '-':
                strcpy(lexeme[tokenCounter], "-");
                tokenType[tokenCounter] = minussym;
                tokenCounter++;
                break;
            case '*':
                strcpy(lexeme[tokenCounter], "*");
                tokenType[tokenCounter] = multsym;
                tokenCounter++;
                break;
            case ',':
                strcpy(lexeme[tokenCounter], ",");
                tokenType[tokenCounter] = commasym;
                tokenCounter++;
                break;
            case '.':
                strcpy(lexeme[tokenCounter], ".");
                tokenType[tokenCounter] = periodsym;
                tokenCounter++;
                break;
            case ';':
                strcpy(lexeme[tokenCounter], ";");
                tokenType[tokenCounter] = semicolonsym;
                tokenCounter++;
                break;
            case '(':
                strcpy(lexeme[tokenCounter], "(");
                tokenType[tokenCounter] = lparentsym;
                tokenCounter++;
                break;
            case ')':
                strcpy(lexeme[tokenCounter], ")");
                tokenType[tokenCounter] = rparentsym;
                tokenCounter++;
                break;
            //multiple symbol cases...
            case '<':
                //if its a less than equal
                if (nextChar == '=') {
                    //copy the symbol the to lexeme
                    strcpy(lexeme[tokenCounter], "<=");
                    //get the token value
                    tokenType[tokenCounter] = leqsym;
                    //increment the count
                    tokenCounter++;
                    //skip the nextChar as this is technically considered one token
                    i++;
                } else if (nextChar == '>') {
                    strcpy(lexeme[tokenCounter], "<>");
                    tokenType[tokenCounter] = neqsym;
                    tokenCounter++;
                    i++;
                } else {
                    strcpy(lexeme[tokenCounter], "<");
                    tokenType[tokenCounter] = lessym;
                    tokenCounter++;
                }
                break;

            case '>':
                if (nextChar == '=') {
                    strcpy(lexeme[tokenCounter], ">=");
                    tokenType[tokenCounter] = geqsym;
                    tokenCounter++;
                    i++;
                } else {
                    strcpy(lexeme[tokenCounter], ">");
                    tokenType[tokenCounter] = gtrsym;
                    tokenCounter++;
                }
                break;
            case '=':
                strcpy(lexeme[tokenCounter], "=");
                tokenType[tokenCounter] = eqsym;
                tokenCounter++;
                break;
            //Checks for colon...
            case ':':
                //checks if next character is =
                if (nextChar == '=') {
                    //if so copy to lexeme
                    strcpy(lexeme[tokenCounter], ":=");
                    //get token value
                    tokenType[tokenCounter] = becomessym;
                    //increment counter
                    tokenCounter++;
                    //skip next token
                    i++;
                    break;
                }
                //if just colon it flows down to default case...
            
            //not a RESERVED SYMBOL or ignored case?
            default:
                //check if digit...
                if (isdigit(currChar)) {
                    //used to count number of digits
                    int bufferCnt = 0;
                    //while the "current Character" is a digit
                    while (isdigit(sourceCode[i])) {
                        //add digit into numIDbuffer
                        numIDBuffer[bufferCnt++] = sourceCode[i];
                        //increment the scan
                        i++;
                    }
                    //decrements by 1 because for loop will miss a char if not done
                    i--;
                    //place the null terminator at the end
                    numIDBuffer[bufferCnt] = '\0';
                    //copy the number into the lexeme
                    strcpy(lexeme[tokenCounter], numIDBuffer);
                    //if max digit len 
                    if (bufferCnt > MAX_DIGIT_LEN){
                        //skipsym
                        tokenType[tokenCounter] = -2;
                    }
                    else {
                        //else numbersym
                        tokenType[tokenCounter] = numbersym;
                    }
                    //increment the token count
                    tokenCounter++;
                }
                //checks if its an alphabet letter
                else if (isalpha(currChar)) {
                    //used to count number of letters/digits
                    int bufferCnt = 0;
                    //after first letter ID can have both digits and letters
                    while (isalpha(sourceCode[i]) || isdigit(sourceCode[i])) {
                        numIDBuffer[bufferCnt++] = sourceCode[i];
                        i++;
                    }
                    i--;
                    numIDBuffer[bufferCnt] = '\0';
                    //copy RESERVED WORD/IDENTIFIER into lexeme
                    strcpy(lexeme[tokenCounter], numIDBuffer);

                //RESERVED WORDS
                if (strcmp(numIDBuffer, "begin") == 0) {
                    tokenType[tokenCounter] = beginsym;
                }
                else if (strcmp(numIDBuffer, "end") == 0) {
                    tokenType[tokenCounter] = endsym;
                }
                else if (strcmp(numIDBuffer, "if") == 0) {
                    tokenType[tokenCounter] = ifsym;
                }
                else if (strcmp(numIDBuffer, "fi") == 0) {
                    tokenType[tokenCounter] = fisym;
                }
                else if (strcmp(numIDBuffer, "then") == 0) {
                    tokenType[tokenCounter] = thensym;
                }
                else if (strcmp(numIDBuffer, "while") == 0) {
                    tokenType[tokenCounter] = whilesym;
                }
                else if (strcmp(numIDBuffer, "do") == 0) {
                    tokenType[tokenCounter] = dosym;
                }
                else if (strcmp(numIDBuffer, "call") == 0) {
                    tokenType[tokenCounter] = callsym;
                }
                else if (strcmp(numIDBuffer, "const") == 0) {
                    tokenType[tokenCounter] = constsym;
                }
                else if (strcmp(numIDBuffer, "var") == 0) {
                    tokenType[tokenCounter] = varsym;
                }
                else if (strcmp(numIDBuffer, "procedure") == 0) {
                    tokenType[tokenCounter] = procsym;
                }
                else if (strcmp(numIDBuffer, "write") == 0) {
                    tokenType[tokenCounter] = writesym;
                }
                else if (strcmp(numIDBuffer, "read") == 0) {
                    tokenType[tokenCounter] = readsym;
                }
                else if (strcmp(numIDBuffer, "else") == 0) {
                    tokenType[tokenCounter] = elsesym;
                }
                else if (strcmp(numIDBuffer, "even") == 0) {
                    tokenType[tokenCounter] = evensym;
                }
                //if none of the RESERVED WORDS match its an IDENTIFIER
                else{
                    tokenType[tokenCounter] = identsym;
                }
                
                //if bufferCount exceeds MAX_ID_LEN
                if (bufferCnt > MAX_ID_LEN) {
                    //error TYPE: ID TOO LONG
                    tokenType[tokenCounter] = -1;
                }
                //increment token counter
                tokenCounter++;
            }
            /*if RESERVED SYMBOL && RESERVED WORD && IGNORED CASES do not match
            it is an INVALID SYMBOL
            */
            else{
                //save whatever invalid symbol to lexeme (end it w/ null term);
                lexeme[tokenCounter][0] = currChar;
                lexeme[tokenCounter][1] = '\0';
                //ERROR CODE: INVALID SYMBOL
                tokenType[tokenCounter] = -3;
            }
            break;
        }
    }

        FILE *out = fopen("tokens.txt", "w");
    //loops through token counter
    for (int currToken = 0; currToken < tokenCounter; currToken++) {
            //if its one of the error codes
        if (tokenType[currToken] == -1 || tokenType[currToken] == -2 || tokenType[currToken] == -3) {
            fprintf(out, "1");
        }
        //if its a number or identifier
        else if (tokenType[currToken] == numbersym || tokenType[currToken] == identsym){
            //print the token value first then the lexeme data
            fprintf(out, "%d %s ", tokenType[currToken], lexeme[currToken]);
        }
        //else just print token value like normal
        else{ 
            fprintf(out, "%d ", tokenType[currToken]);
        }
        fprintf(out, "\n");
    }

    fclose(out);


    //free individual lexemes
    for (int n = 0; n < sourceSize; n++){
        free(lexeme[n]);
    }
    //free lexeme block
    free(lexeme);
    //free token value block
    free(tokenType);
}

int main(int argc, char *argv[]) {
    //only put in one file
    if (argc != 2) {
        fprintf(stderr, "Error: Must provide exactly one input file.\n");
        return -1;
    }

    FILE *input = fopen(argv[1], "r");
    //obtains file length
    fseek(input, 0, SEEK_END);
    int fileLen = ftell(input);
    fseek(input, 0, SEEK_SET);
    //create array to store file
    char *fileString = malloc(sizeof(char) * (fileLen + 1));


    int i = 0;
    char currChar;
    //while the current character is not the EOF char...
    while ((currChar = fgetc(input)) != EOF){
        //insert char into array to store file
        fileString[i] = currChar;
        //increment to next char
        i++;
    }
    //end w/ null terminator
    fileString[i] = '\0';
    
    //close file
    fclose(input);

    ////calls function prints lexeme table and token list
    lexemeTable(fileString, i);

    //frees fileString
    free(fileString);
    return 0;
}
