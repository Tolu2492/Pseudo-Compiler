#include <stdio.h>
#include <string.h>

//given base function
int base(int PAS[], int BP, int L) {
    int arb = BP;
    while (L > 0) {
        arb = PAS[arb];
        L--;
    }
    return arb;
}

void printTrace(int PC, int BP, int SP, int PAS[], int initialBP) {
    // after OP L and M print... print the PC BP and SP at that moment
    printf("%4d %4d %4d   ", PC, BP, SP);

    //Counts BPs...
    int bpMarkers[100];
    int count = 0;
    int temp = BP;
    
    //loops until reaches root AR
    while (temp > 0) {
        //saves the ARs BP
        bpMarkers[count++] = temp;
        //goes to nexts AR static link
        temp = PAS[temp];
    }

    //prints from first BP to current SP to avoid prev entered values showing up
    for (int i = initialBP; i >= SP; i--) {
        //loops through BP we counted
        for (int j = 0; j < count; j++) {
            //if the current point we are at is a BPmarker insert separator unless it is the first BP
            if (i == bpMarkers[j] && i != initialBP) {
                printf("| ");
            }
        }
        //then print the ith point in the stack
        printf("%3d ", PAS[i]);
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    //makes it so only one input is used
    if (argc != 2) {
        fprintf(stderr, "Error: Must provide exactly one input file.\n");
        return -1;
    }

    //starts the PAS array initialized to zero
    int PAS[500] = {0};
    //opens input file
    FILE *input = fopen(argv[1], "r");
    //initializes index, OP, L, and M
    int index = 499;
    int IR_OP = 0, IR_L = 0, IR_M = 0;

    //loads the input file into the array while there are 3 numbers in the line
    while (fscanf(input, "%d %d %d", &IR_OP, &IR_L, &IR_M) == 3) {
        //loads OPcode first then Lexico data then M field and updates index
        PAS[index] = IR_OP;
        PAS[index - 1] = IR_L;
        PAS[index - 2] = IR_M;
        index -= 3;
    }
    //initializes registers
    int PC = 499;
    //stack pointer on top of updated index
    int SP = index + 1;
    //Base pointer at bottom of current AR
    int BP = SP - 1;
    //used to store the home AR (first)
    int InitialBP = BP;
    //halt flag
    int halt = 0;

    //Output header
    printf("%-3s %5s %7s %5s %4s %4s      %s\n", "OP", "L", "M", "PC", "BP", "SP", "stack");
    //Intial values after loading of input file
    printf("Initial values:     %4d %4d %4d\n", PC, BP, SP);

    //PM/0 Instruction set running until halt flag is raised
    while (!halt) {
        //Passes info
        IR_OP = PAS[PC];
        IR_L = PAS[PC - 1];
        IR_M = PAS[PC - 2];
        PC -= 3;
        
        //if (OPCODE)...
        switch (IR_OP) {
            case 1:
                //literal push
                SP = SP - 1;
                PAS[SP] = IR_M;
                printf("%-3s %5d %7d   ", "LIT", IR_L, IR_M);
                printTrace(PC, BP, SP, PAS, InitialBP);
                break;

            case 2: //Operation (M)
                //if (M)...
                switch (IR_M) {
                    case 0: //Returns and goes back to previous AR
                        //makes stack pointer the value before the base pointer (from last AR) and updates the corresponding BP and PC
                        SP = BP + 1;
                        BP = PAS[SP - 2];
                        PC = PAS[SP - 3];
                        printf("%-3s %5d %7d   ", "RTN", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 1: //ADDition
                        PAS[SP + 1] = PAS[SP + 1] + PAS[SP];
                        //moves stack pointer up 1 (literally) but down by one(sinces stack grows downward) [0 0 0 5(sp)] [0 0 0(sp+1) 5]
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "ADD", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 2: // SUBtraction
                        PAS[SP + 1] = PAS[SP + 1] - PAS[SP];
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "SUB", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 3: // MULtiplication
                        PAS[SP + 1] = PAS[SP + 1] * PAS[SP];
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "MUL", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 4: // DIVision
                        PAS[SP + 1] = PAS[SP + 1] / PAS[SP];
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "DIV", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 5: //return 1 if values equal 0 if no
                        PAS[SP + 1] = (PAS[SP + 1] == PAS[SP]);
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "EQL", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 6: //return 1 if values NOT equal 0 if equal
                        PAS[SP + 1] = (PAS[SP + 1] != PAS[SP]);
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "NEQ", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 7: //return 1 if value below top is less than top 0 if not
                        PAS[SP + 1] = (PAS[SP + 1] < PAS[SP]);
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "LSS", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 8: //return 1 if value below top is less than or equal to top 0 if not
                        PAS[SP + 1] = (PAS[SP + 1] <= PAS[SP]);
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "LEQ", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 9: // return 1 if value below top is greater than top 0 if not
                        PAS[SP + 1] = (PAS[SP + 1] > PAS[SP]);
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "GTR", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 10: // return 1 if value below top is greater than or equal to top 0 if not
                        PAS[SP + 1] = (PAS[SP + 1] >= PAS[SP]);
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "GEQ", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                    case 11: //return 1 if top of stack is even else 0
                        PAS[SP + 1] = (PAS[SP] % 2 == 0);
                        SP = SP + 1;
                        printf("%-3s %5d %7d   ", "EVEN", IR_L, IR_M);
                        printTrace(PC, BP, SP, PAS, InitialBP);
                        break;
                }
                break;

            case 3: //Load value to top of stack
                SP = SP - 1;
                //loads value from offset of M to the ARs stack top L levels down
                PAS[SP] = PAS[base(PAS, BP, IR_L) - IR_M];
                printf("%-3s %5d %7d   ", "LOD", IR_L, IR_M);
                printTrace(PC, BP, SP, PAS, InitialBP);
                break;

            case 4: //STOres top of stack at AR level L at offset M 
                PAS[base(PAS, BP, IR_L) - IR_M] = PAS[SP];
                SP = SP + 1;
                printf("%-3s %5d %7d   ", "STO", IR_L, IR_M);
                printTrace(PC, BP, SP, PAS, InitialBP);
                break;

            case 5: //CAL (creates new activation record)
                PAS[SP - 1] = base(PAS, BP, IR_L); //points to base of L
                PAS[SP - 2] = BP; //keeps the old BP
                PAS[SP - 3] = PC; //keeps to old PC
                //makes the base pointer above the prev AR stack top
                BP = SP - 1;
                //sets PC to address M
                PC = 499 - IR_M;
                printf("%-3s %5d %7d   ", "CAL", IR_L, IR_M);
                printTrace(PC, BP, SP, PAS, InitialBP);
                break;

            case 6: //Allocates M spaces in stack (each initialized to 0)
                SP = SP - IR_M;
                printf("%-3s %5d %7d   ", "INC", IR_L, IR_M);
                printTrace(PC, BP, SP, PAS, InitialBP);
                break;

            case 7: //jump to address M
                PC = 499 - IR_M;
                printf("%-3s %5d %7d   ", "JMP", IR_L, IR_M);
                printTrace(PC, BP, SP, PAS, InitialBP);
                break;

            case 8: //jump to address M if top is 0
                if (PAS[SP] == 0) {
                    PC = 499 - IR_M;
                }
                //then pop the top
                SP = SP + 1;
                printf("%-3s %5d %7d   ", "JPC", IR_L, IR_M);
                printTrace(PC, BP, SP, PAS, InitialBP);
                break;

            case 9: //SYS calls
                switch (IR_M) {
                    case 1: //output integer at top
                        printf("Output result is: %d\n", PAS[SP]);
                        SP = SP + 1;
                        break;
                    case 2: //input integer and push to top
                        printf("Please Enter an Integer: ");
                        SP = SP - 1;
                        scanf("%d", &PAS[SP]);
                        break;
                    case 3: //halt flag raised end program
                        halt = 1;
                        break;
                }
                printf("%-3s %5d %7d   ", "SYS", IR_L, IR_M);
                printTrace(PC, BP, SP, PAS, InitialBP);
                break;
        }
    }
}
