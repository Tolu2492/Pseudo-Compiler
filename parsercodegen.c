#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TOKENS 500*3
#define MAX_CODE 500*3
#define MAX_SYMTABLESIZE 500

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

typedef enum {
    //load constant
    LIT = 1, 
    //operation code
    OPR = 2,
    //load value to top of stack
    LOD = 3,
    //store top stack
    STO = 4,
    //call procedure
    CAL = 5,
    //allocate space
    INC = 6,
    //jump
    JMP = 7,
    //conditional jump
    JPC = 8,
    //system call
    SYS = 9
} coreInstrSet;

typedef enum {
    //return from procedure
    RET = 0,
    //add op
    ADD = 1,
    //subtract op
    SUB = 2,
    //multiply op
    MUL = 3,
    //divide op
    DIV = 4,
    //equal op
    EQL = 5,
    //not equal op
    NEQ = 6,
    //less than
    LSS = 7,
    //less than equal
    LEQ = 8,
    //greater than
    GTR = 9,
    //greater than equal
    GEQ = 10,
    //even
    EVEN = 11
} OpcodeOperator;

//token struct
typedef struct {
    int type;
    char lexeme[12];
} Token;

//symbol table struct
typedef struct {
    // 1=const, 2=var, 3=proc
    int kind;
    char name[12];
    int val;
    int level;
    int addr;
    int mark;
} symbol;

//assembly code struct
typedef struct {
    int op;
    int l;
    int m;
} Instruction;

//tokens array
Token tokens[MAX_TOKENS];
int tokenCount = 0;
int cur = 0;
//symbol table
symbol symTable[MAX_SYMTABLESIZE];
int symTableSize = 0;

//assembly code array
Instruction code[MAX_CODE];
int code_count = 0;

//ERROR MESSAGES
const char *scanningError = "Error: Scanning error detected by lexer (skipsym present)";
const char *periodError = "Error: program must end with period";
const char *keywordIDError = "Error: const, var, and read keywords must be followed by identifier";
const char *declSymError = "Error: symbol name has already been declared";
const char *AssignEqualError = "Error: constants must be assigned with =";
const char *AssignIntError = "Error: constants must be assigned an integer value";
const char *semicolonError= "Error: constant and variable declarations must be followed by a semicolon";
const char *undeclIDError = "Error: undeclared identifier";
const char *varOnlyError = "Error: only variable values may be altered";
const char *becomesError = "Error: assignment statements must use :=";
const char *beginEndError = "Error: begin must be followed by end";
const char *ifThenError = "Error: if must be followed by then";
const char *whileDoError = "Error: while must be followed by do";
const char *conditionError= "Error: condition must contain comparison operator";
const char *rparenthError = "Error: right parenthesis must follow left parenthesis";
const char *arithmeticError = "Error: arithmetic equations must contain operands, parentheses, numbers, or symbols";
const char *stmntCallError = "Error: call statement may only target procedures";
const char *procdeclError = "Error: procedure declaration must be followed by a semicolon";
const char *ifelseError = "Error: if statement must include else clause";
const char *fielseError = "Error: else must be followed by fi";

void program();
void block();
int const_declaration();
int var_declaration();
void proc_declaration();
void statement();
void condition();
void expression();
void term();
void factor();

void readTokens() {
    FILE *txtTokens = fopen("tokens.txt", "r");

    tokenCount = 0;
    char buffer[128];
    while (fgets(buffer, sizeof(buffer), txtTokens)) {
        //const? var? ...
        int type;
        //store potential ID/var value
        char lex[12] = "";
        //if only reads first num... store in type if also reads var store in lex
        if (sscanf(buffer, "%d %s", &type, lex) >= 1) {
            tokens[tokenCount].type = type;
            strcpy(tokens[tokenCount].lexeme, lex);
            //increases token count per read
            tokenCount++;
        }
    }
    fclose(txtTokens);
}

void errorMsg(const char *msg) {
    //prints to terminal
    printf("%s\n", msg);
    //opens outputfile
    FILE *outputFile = fopen("elf.txt", "w");
    //prints to outputfile
    fprintf(outputFile, "%s\n", msg);
    fclose(outputFile);
    //ends program
    exit(0);
    
}

void instrADD(int op, int l, int m) {
    //adds instr to assembly code array
    code[code_count].op = op;
    code[code_count].l = l;
    code[code_count].m = m;
    //increase count
    code_count++;
}

int lookupSym(const char *name) {
    //Searches from newest symbol to oldest
    for (int i = symTableSize - 1; i >= 0; i--) {
        //if still active and name matches... return i
        if (symTable[i].mark == 0 && strcmp(symTable[i].name, name) == 0) {
            return i;
        }
    }
    //cannot find lookup
    return -1;
}

int addSymbol(int kind, const char *name, int val, int level, int addr) {
    //check if sym was redecl...
    for (int i = symTableSize - 1; i >= 0; i--) {
        //once out of level...
        if (symTable[i].level < level){
            //get out
            break;
        }
        //if active and match...
        if (symTable[i].mark == 0 && strcmp(symTable[i].name, name) == 0) {
            //redecl error
            errorMsg(declSymError);
        }
    }
    //symbol add setup
    symbol sym;
    sym.kind = kind;
    strcpy(sym.name, name);
    sym.val = val;
    sym.level = level;
    sym.addr = addr;
    sym.mark = 0;

    symTable[symTableSize] = sym;
    //increment sym count
    symTableSize++;

    //return index
    return symTableSize - 1;
}

void program() {
    //parses a block
    block(0);
    //if curr token is not a period
    if (tokens[cur].type != periodsym){
        //...expected period at the end of block...
        errorMsg(periodError);
    }
    //if no error we are done HALT code
    instrADD(SYS, 0, 3);
}

void block(int lexLvl) {
    //saves symbol count as block sym start
    int symStart = symTableSize;
    //saves jump point
    int jmp_index = code_count;
    //writes jump assembly
    instrADD(JMP, 0, 0);

    //runs const declarations of block
    const_declaration(lexLvl);
    //runs var declarations of block and saves the number of variables
    int numVars = var_declaration(lexLvl);
    proc_declaration(lexLvl);


    //saves main code start
    int mainStart = code_count;
    code[jmp_index].m = mainStart * 3;

    //INCs space for SL DL RET and all vars in block
    instrADD(INC, 0, 3 + numVars);

    //then parses statement
    statement(lexLvl);
    
    //end of block... mark symbols as used.
    for (int i = symStart; i < symTableSize; i++) {
        symTable[i].mark = 1;
    }
}


int const_declaration(int lexLvl) {
    //if a const...
    if (tokens[cur].type == constsym) {
        //while true (theres a comma)
        do {
            //increment
            cur++;
            //if there is no id
            if (tokens[cur].type != identsym){
                //must be followed by ID
                errorMsg(keywordIDError);
            }
            //stores id name
            char name[12];
            //copies from lexeme to name
            strcpy(name, tokens[cur].lexeme);
            //next token
            cur++;
            //if no equal sign...
            if (tokens[cur].type != eqsym){
                //error consts must be assgn w/ equal
                errorMsg(AssignEqualError);
            }
            //next token if no error
            cur++;
            //if there is no number afterwards...
            if (tokens[cur].type != numbersym){
                //error pls assign integer
                errorMsg(AssignIntError);
            }
            //add LIT value str to int
            int val = atoi(tokens[cur].lexeme);
            //add symbol const varnam lexLvl and addr
            addSymbol(1, name, val, lexLvl, 0);
            cur++;
        } while (tokens[cur].type == commasym);
        //if no semicolon...
        if (tokens[cur].type != semicolonsym){
            //error no semicolon 
            errorMsg(semicolonError);
        }
        //next token
        cur++;
    }
    return 0;
}

int var_declaration(int lexLvl) {
    int count = 0;
    //if var symbol
    if (tokens[cur].type == varsym) {
        //while true (there is a comma)...
        do {
            //next token
            cur++;
            //if no ID...
            if (tokens[cur].type != identsym){
                errorMsg(keywordIDError);
            }
            //add var symbol update count...
            char name[12];
            strcpy(name, tokens[cur].lexeme);
            addSymbol(2, name, 0, lexLvl, 3 + count);
            cur++;
            count++;
        } while (tokens[cur].type == commasym);

        //if no semicolon...
        if (tokens[cur].type != semicolonsym){
            errorMsg(semicolonError);
        }
        //next token
        cur++;
    }
    //return variable count
    return count;
}

void proc_declaration(int lexLvl) {
    while (tokens[cur].type == procsym) {
        //take procedure sym
        cur++;

        //if not ID...
        if (tokens[cur].type != identsym) {
            errorMsg(keywordIDError);
        }

        //store proc name
        char name[12];
        strcpy(name, tokens[cur].lexeme);
        cur++;

        //if no semicolon symbol...
        if (tokens[cur].type != semicolonsym) {
            errorMsg(semicolonError);
        }
        //next token
        cur++;

        //insert proc symbol to table 
        int addr = code_count;
        addSymbol(3, name, 0, lexLvl, addr * 3);

        //inner block lexLvl + 1
        block(lexLvl + 1);

        //end of proc block... add return opcode
        instrADD(OPR, 0, RET);

        //if no semicolon after block... 
        if (tokens[cur].type != semicolonsym) {
            errorMsg(procdeclError);
        }
        //get next token
        cur++;
    }
}


void statement(int lexLvl) {
        //if the current token is not ID,call,begin,if,while,read, or write then empty statement...
        if (!(tokens[cur].type == identsym ||
        tokens[cur].type == callsym ||
        tokens[cur].type == beginsym ||
        tokens[cur].type == ifsym ||
        tokens[cur].type == whilesym ||
        tokens[cur].type == readsym ||
        tokens[cur].type == writesym)) 
        {
        //return the empty stmnt
        return;
    }

    //points to current token
    Token *t = &tokens[cur];
    //If its an ID
    if (t->type == identsym) {

        int tokenIndex = lookupSym(t->lexeme);
        //undeclared error
        if (tokenIndex == -1){
            errorMsg(undeclIDError);
        }
        //if not a var
        if (symTable[tokenIndex].kind != 2){
            //error only vars
            errorMsg(varOnlyError);
        }
        //next token
        cur++;
        //if not a become symbol 
        if (tokens[cur].type != becomessym){
            //error only become symbol allowed
            errorMsg(becomesError);
        }
        //next token
        cur++;
        expression(lexLvl);
        //store instruction
        instrADD(STO, lexLvl - symTable[tokenIndex].level, symTable[tokenIndex].addr);
        //if semicolon symbol 
        if (tokens[cur].type == semicolonsym){
            //consume token
            cur++;
        }
        return;
    }

    else if (t->type == callsym){
        cur++;
        //if not ID...
        if (tokens[cur].type != identsym) {
            errorMsg(keywordIDError);
        }
        //get call index
        int calIndex = lookupSym(tokens[cur].lexeme);
        //undeclared error
        if (calIndex == -1) {
            errorMsg(undeclIDError);
        }
        //if not a proc in symtable...
        if (symTable[calIndex].kind != 3) {
            errorMsg(stmntCallError);
        }
        //add call w/ lex level-symtable level, and addr
        instrADD(CAL, lexLvl - symTable[calIndex].level, symTable[calIndex].addr);
        //get next token
        cur++;
        return;

    }

    else if (t->type == beginsym) {
        //if begin sym get next token
        cur++;
        //after begin parses one statement
        statement(lexLvl);
        //if isnt endsym & isnt periodsym(for ~(ENDSYM) syntax errors)
        while (tokens[cur].type != endsym && tokens[cur].type != periodsym) {
            //parses more statements seperated by semicolons
            if (tokens[cur].type == semicolonsym){
                //get next token
                cur++;
            }
            //statement
            statement(lexLvl);
        }
        //if token isnt endsym
        if (tokens[cur].type != endsym) {
            //error MSG no endsym 
            errorMsg(beginEndError);
        }
        //if not error get next token
        cur++;
        //fall back
        return;
    }
    //if ifsym
    else if (t->type == ifsym) {
        //get next token
        cur++;
        //run condition
        condition(lexLvl);
        //then store curr index in jpc point
        int jpcIndex = code_count;
        //start JPC assenbly code
        instrADD(JPC, 0, 0);
        //if no end symbol
        if (tokens[cur].type != thensym){
            //Error no then statement
            errorMsg(ifThenError);
        }
        //get next token
        cur++;
        //run statement 
        statement(lexLvl);

        //jmp point for else stmnt
        int jmpIndex = code_count;
        instrADD(JMP, 0, 0);

        //JPC M is codecount
        code[jpcIndex].m = code_count * 3;

        //if else not found...
        if (tokens[cur].type != elsesym){
            errorMsg(ifelseError);
        }
        //get next token run statement
        cur++;
        statement(lexLvl);

        //if token is not fisym
        if (tokens[cur].type != fisym){
            errorMsg(fielseError);
        }
        //next token
        cur++;
        //JMP to end
        code[jmpIndex].m = code_count * 3;
        return;
    }
    //if whilesym
    else if (t->type == whilesym) {
        //get next token
        cur++;
        //store loop start point
        int loop_index = code_count;
        //does condition
        condition(lexLvl);
        //if no dosym
        if (tokens[cur].type != dosym){
            //Error msg while must follow do
            errorMsg(whileDoError);
        }
        //get next token
        cur++;
        //jpc point for if condition false
        int jpcIndex = code_count;
        //starts jpc
        instrADD(JPC, 0, 0);
        //reads statement
        statement(lexLvl);
        //JMP for back to loop start to test condition
        instrADD(JMP, 0, loop_index * 3);
        //jump past loop 
        code[jpcIndex].m = code_count * 3;
        return;
    }
    //if a readsym...
    else if (t->type == readsym) {
        //get next token
        cur++;
        //if not an identifier sym
        if (tokens[cur].type != identsym){
            //error needs to be a identifer
            errorMsg(keywordIDError);
        }
        //stores readIndex
        int readIndex = lookupSym(tokens[cur].lexeme);
        //if return -1
        if (readIndex == -1){
            //error message ID NOT FOUND
            errorMsg(undeclIDError);
        }
        //if its not a variable
        if (symTable[readIndex].kind != 2){
            //ERROR only var allowed
            errorMsg(varOnlyError);
        }
        //get next token
        cur++;
        //add read instrct
        instrADD(SYS, 0, 2);
        //adds store instrct
        instrADD(STO, lexLvl - symTable[readIndex].level, symTable[readIndex].addr);
        //if cur token is semicolon
        if (tokens[cur].type == semicolonsym){
            //get next token
            cur++;
        }
        return;
    }
    //if writesym...
    else if (t->type == writesym) {
        //get next token
        cur++;
        //runs expression
        expression(lexLvl);
        //adds write instrct
        instrADD(SYS, 0, 1);
        //if curr token is semicolon
        if (tokens[cur].type == semicolonsym){
            //get next token
          cur++;  
        } 
        return;
    }

}

void condition(int lexLvl) {
    //if even symbol
    if (tokens[cur].type == evensym) {
        //get next token
        cur++;
        expression(lexLvl);
        //adds EVEN instrct
        instrADD(OPR, 0, EVEN);
    } 
    else {
        //runs expression
        expression(lexLvl);
        //store operator
        int operator = tokens[cur].type;
        //none of the operators found...
        if (!(operator == eqsym || operator == neqsym || operator == lessym || operator == leqsym || operator == gtrsym || operator == geqsym)){
            //error must be a operator
            errorMsg(conditionError);
        }
        //get next token
        cur++;
        expression(lexLvl);
        if (operator == eqsym){
            //if eqsym add instrct
            instrADD(OPR, 0, EQL);
        }
        else if (operator == neqsym){
            //if neqsym add instrct
            instrADD(OPR, 0, NEQ);
        }
        else if (operator == lessym){
            //...
            instrADD(OPR, 0, LSS);
        }
        else if (operator == leqsym){

            //...
            instrADD(OPR, 0, LEQ);
        }
        else if (operator == gtrsym){
            //...
            instrADD(OPR, 0, GTR);
        }
        else if (operator == geqsym){
            //...
         instrADD(OPR, 0, GEQ);   
        }
    }
}

void expression(int lexLvl) {;
    //if minus sym get next token
    if (tokens[cur].type == minussym) {
        cur++;
    } 
    //if plussym get next token
    else if (tokens[cur].type == plussym){
        cur++;
    }
    //runs term
    term(lexLvl);
    //while current token is plus/minussym
    while (tokens[cur].type == plussym || tokens[cur].type == minussym) {
        //stores operator
        int operator = tokens[cur].type;
        //gets next token
        cur++;
        //does term
        term(lexLvl);
        //if its a plussym
        if (operator == plussym){
            //add instruction
            instrADD(OPR, 0, ADD);
        }
        else {
            //sub instruction
            instrADD(OPR, 0, SUB);
        }
    }
}

void term(int lexLvl) {
    //factor
    factor(lexLvl);
    //while multiply or divide sym
    while (tokens[cur].type == multsym || tokens[cur].type == slashsym) {
        //store operator
        int operator = tokens[cur].type;
        //get next token
        cur++;
        //runs factor
        factor(lexLvl);
        //if multiply
        if (operator == multsym) {
            //mult instrct
            instrADD(OPR, 0, MUL);}
        else {
            //else divide instrct
            instrADD(OPR, 0, DIV);
        }
    }
}

void factor(int lexLvl) {
    //if ID sym
    if (tokens[cur].type == identsym) {
        //lookup symbol
        int idIndex = lookupSym(tokens[cur].lexeme);
        //if ID not founbd 
        if (idIndex == -1){
            //error msg undeclared ID
            errorMsg(undeclIDError);
        }
        //if its a constant
        if (symTable[idIndex].kind == 1) {
            //Add lit to instrct
            instrADD(LIT, 0, symTable[idIndex].val);
        }
        else {
            //else its var add to instrct
            instrADD(LOD, lexLvl - symTable[idIndex].level, symTable[idIndex].addr);
        }
        //get next token
        cur++;

    }
    //if numbersym
    else if (tokens[cur].type == numbersym) {
        //add lit to instrct of curr token value
        instrADD(LIT, 0, atoi(tokens[cur].lexeme));
        //get next token
        cur++;
    }
    //if left parenthesis sym...
    else if (tokens[cur].type == lparentsym) {
        //get next token
        cur++;
        //run expression
        expression(lexLvl);
        //if symbol not right parenthesis
        if (tokens[cur].type != rparentsym) {
            //error right must follow left 
            errorMsg(rparenthError);
        }
        //get next token
        cur++;
    } else {
        //else arithmetic error
        errorMsg(arithmeticError);
    }
}


void printOutput() {
    printf("Assembly Code:\n\nLine OP L M\n\n");
    //loops through code count
    for (int i = 0; i < code_count; i++) {
        //initiate mnemonic char
        char *mnemonic;
        // if case LIT (1) write LIT to terminal... case OPR(2) write OPR to terminal...
        switch (code[i].op) {
            case LIT: {
                mnemonic = "LIT";
                break;
            }   
            case OPR: {
                mnemonic = "OPR"; 
                break;
            }
            case LOD: {
                mnemonic = "LOD";
                 break;
            }
            case STO: {
                mnemonic = "STO";
                break;}
            case CAL: {
                mnemonic = "CAL";
                break;
            }
            case INC:{
                mnemonic = "INC";
                break;
            }
            case JMP: {
                mnemonic = "JMP"; 
                break;
            }
            case JPC: {
                mnemonic = "JPC";
                break;
            }
            case SYS: {
                mnemonic = "SYS";
                break;
            }
        }
        //prints code line # OPCODE Letters level and M addr to terminal
        printf("%d %-3s %d %d\n", i, mnemonic, code[i].l, code[i].m);
    }
    //prints symbol table to terminal
    printf("\nSymbol Table:\n\nKind | Name | Value | Level | Address | Mark\n");
    for (int i = 0; i < symTableSize; i++) {
        //at symbol i...
        symbol *curSymbol = &symTable[i];
        //prints kind, name, value, level, addr, and mark
        printf("%d | %s | %d | %d | %d | %d\n", curSymbol->kind, curSymbol->name, curSymbol->val, curSymbol->level, curSymbol->addr, curSymbol->mark);
    }

    //for output file
    FILE *outFile = fopen("elf.txt", "w");
    for (int i = 0; i < code_count; i++) {
        //print opcode numbering, lex level, and M addr
        fprintf(outFile, "%d %d %d\n", code[i].op, code[i].l, code[i].m);
    }
    //close file
    fclose(outFile);
}

int main() {
    //opens tokens.txt
    FILE *input = fopen("tokens.txt", "r");

    //read tokens
    readTokens();
    //closes after readTokens
    fclose(input);
    //loop through token list
    for (int i = 0; i < tokenCount; i++){
        if (tokens[i].type == skipsym){
            //errorMsg if skipsym spotted
            errorMsg(scanningError);
        }
    }

    //runs program function
    program();
    //prints output to elf and terminal
    printOutput();
    return 0;
}
