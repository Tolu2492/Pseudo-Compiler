# Pseudo-Compiler

A collection of systems software assignments that together implement a full PL/0 compiler: lexical analysis, parsing/code generation, and execution on a PM/0 virtual machine.

- lex.c is used to tokenize a given set of PL/0 code (does not act on errors).
- parsercodegen.c takes in the tokenize PL/0 code and converts to P-machine code.
- vm.c is used to run the produced P-machine code and construct a stack based architecture.

## TODO
- Rework I/O structure to eliminate assignment-specific intermediate files (tokens.txt, elf.txt) and use data flow between files.
- Add full nested procedure support in `parsercodegen.c` including:
  - multi-level lexical scoping
  - correct static link (SL) resolution
  - proper symbol table level tracking
