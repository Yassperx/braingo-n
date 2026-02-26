#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <stdbool.h>

#define DEBUG 1
#define MAXSIZE 10000
#define STACK_SIZE 10000

int C = false;
FILE *COUT;

typedef struct State {
  unsigned p;
  long long b[MAXSIZE];
} State;

void StateRight(State *s){
  if (C) fprintf(COUT, "R ");
  else {
    s->p++;
    s->p %= MAXSIZE;
  }
}

void StateLeft(State *s){
  if (C) fprintf(COUT, "L ");
  else {
    s->p--;
    s->p += MAXSIZE;
    s->p %= MAXSIZE;
  }
}

void StateInc(State *s){
  if (C) fprintf(COUT, "I ");
  else  s->b[s->p]++;
}

void StateDec(State *s){
  if (C) fprintf(COUT, "D ");
  else s->b[s->p]--;
}

void StateReadChar(State *s){
  if (C) fprintf(COUT, "T ");
  else s->b[s->p] = getchar();
}

void StateOutChar(State *s){
  if (C) fprintf(COUT, "O ");
  else {
    unsigned char c = (unsigned char)(s->b[s->p] % 256);
    putchar(c);
  }
}

void StateReadInt(State *s){
  if (C) fprintf(COUT, "K ");
  else scanf("%lld", &s->b[s->p]);
}

void StateOutInt(State *s){
  if (C) fprintf(COUT, "J ");
  else printf("%lld", s->b[s->p]);
}

bool StateZero(State *s){
  return s->b[s->p] == 0;
}

void StateDebug(State *s){
  printf("\npointer : %d, pointer value : %lld\n", s->p, s->b[s->p]);
  for (int t=0;t<MAXSIZE;t++){
    printf("%lld ", s->b[t]);
  }
  printf("\n");
}

typedef enum InstructionKind {
  INST_CHAR, INST_MACRO
} InstructionKind;

typedef struct Instruction {
  InstructionKind kind;
  union {
    char instruction;
    char *macro;
  } as;  
} Instruction;

typedef struct Program {
  struct Program *parent;
  char *name;
  Instruction *instruction;
  struct Program *macro;
  size_t i_count;
  size_t m_count;
} Program;

void ParseFile(char *filename, char** buffer) {
  FILE *file = fopen(filename, "r");
  if (!file) return;
  fseek(file, 0, SEEK_END);
  long count = ftell(file);
  fseek(file, 0, SEEK_SET);
  *buffer = malloc((count + 1) * sizeof(char));
  if (!*buffer) { fclose(file); return; }
  fread(*buffer, sizeof(char), count, file);
  (*buffer)[count] = '\0';
  fclose(file);
}

void ParseCode(Program *p, char *code) {
  p->m_count = 0;
  p->i_count = 0;
  
  for (int i = 0; code[i] != '\0'; i++) {
    switch (code[i]) {
      case '@': {
        size_t r = i + 1;
        if (!isalpha(code[r])) { 
          printf("Unknown Token %c at %zu\n", code[r], r); exit(1);
        }
        r++;
        while (isalnum(code[r])) r++;
        if (code[r] != '(') {
          printf("Expected parenthesis at char %zu\n", r); exit(1);
        }
        size_t t = 1, j = r + 1;
        while (t != 0 && code[j] != '\0') {
          t -= (code[j] == ')');
          t += (code[j] == '(');
          if (t != 0) j++;
        }
        if (code[j] == '\0') { printf("Expected body end at %zu\n", r); exit(1); }
        i = j;
        p->m_count++;
        break;
      }
      case '!': {
        size_t r = i + 1;
        if (!isalpha(code[r])) { 
          printf("Unknown Token %c at %zu\n", code[r], r); exit(1);
        }
        r++;
        while (isalnum(code[r])) r++;
        i = r - 1;
        p->i_count++;
        break;
      }
      case '>': {p->i_count++;break;} 
      case '<': {p->i_count++;break;}
      case '+': {p->i_count++;break;}
      case '-': {p->i_count++;break;}
      case '[': {p->i_count++;break;}
      case ']': {p->i_count++;break;}
      case '.': {p->i_count++;break;}
      case ',': {p->i_count++;break;}
      case ';': {p->i_count++;break;}
      case '%': {p->i_count++;break;}
      case ':': {p->i_count++;break;}
      case ' ': {break;}
      case '\n': {break;}
      case '\t': {break;}
      default: {break;}
    }
  }
  p->instruction = malloc(sizeof(Instruction) * (p->i_count + 1));
  if (!p->instruction) exit(1);
  p->macro = malloc(sizeof(Program) * (p->m_count + 1));
  if (!p->macro) exit(1);
  size_t pm = 0, pi = 0;
  for (int i = 0; code[i] != '\0'; i++) {
    switch (code[i]) {
      case '@': {
        p->macro[pm] = (Program){0};
        size_t l = i + 1, r = i + 1;
        if (!isalpha(code[r])) { 
          printf("Unknown Token %c at %zu\n", code[r], r); exit(1);
        }
        r++;
        while (isalnum(code[r])) r++;
        if (code[r] != '(') { 
          printf("Expected parenthesis at char %zu\n", r); exit(1);
        }
        p->macro[pm].name = malloc(sizeof(char) * (r - l + 1));
        if (!p->macro[pm].name) exit(1);
        for (size_t k = l; k < r; k++) {
          p->macro[pm].name[k - l] = code[k];
        }
        p->macro[pm].name[r - l] = '\0';
        r++;
        size_t t = 1, j = r;
        while (t != 0 && code[j] != '\0') {
          t -= (code[j] == ')');
          t += (code[j] == '(');
          if (t != 0) j++;
        }
        if (code[j] == '\0') { 
          printf("Expected body end at %zu\n", r); exit(1);
        }
        char *ncode = malloc(sizeof(char) * (j - r + 1));
        if (!ncode) exit(1);
        for (size_t k = r; k < j; k++) {
          ncode[k - r] = code[k];
        }
        ncode[j - r] = '\0';
        bool found = false;
        Program *cur = p;
        while (cur != NULL) {
          size_t limit = (cur == p) ? pm : cur->m_count;
          for (size_t pmm = 0; pmm < limit; pmm++) {
            if (strcmp(cur->macro[pmm].name, p->macro[pm].name) == 0) {
              found = true; break;
            }
          }
          if (found) break;
          cur = cur->parent;
        }
        if (found) {printf("Macro already %s existing\n", p->macro[pm].name); exit(1);}
        p->macro[pm].parent = p;
        ParseCode(&p->macro[pm], ncode);
        i = j;
        pm++;
        free(ncode);
        break;
      }
      case '!': {
        p->instruction[pi] = (Instruction){0};
        size_t l = i + 1, r = i + 1;
        if (!isalpha(code[r])) { 
          printf("Unknown Token %c at %zu\n", code[r], r); exit(1);
        }
        r++;
        while (isalnum(code[r])) r++;
        i = r - 1;
        p->instruction[pi].as.macro = malloc(sizeof(char) * (r - l + 1));
        if (!p->instruction[pi].as.macro) exit(1);
        for (size_t k = l; k < r; k++) {
          p->instruction[pi].as.macro[k - l] = code[k];
        }
        p->instruction[pi].kind = INST_MACRO;
        p->instruction[pi].as.macro[r - l] = '\0';
        bool found = false;
        Program *cur = p;
        while (cur != NULL) {
          size_t limit = (cur == p) ? pm : cur->m_count;
          for (size_t pmm = 0; pmm < limit; pmm++) {
            if (strcmp(cur->macro[pmm].name, p->instruction[pi].as.macro) == 0) {
              found = true; break;
            }
          }
          if (found) break;
          cur = cur->parent;
        }
        if (!found) { 
          printf("Unknown macro %s at char %d\n", p->instruction[pi].as.macro, i); exit(1);
        }
        pi++;
        break;
      }
      case '>': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '<': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '-': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '+': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '[': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case ']': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '.': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case ',': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case ';': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '%': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case ':': {p->instruction[pi] =(Instruction){0}; p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case ' ': {break;}
      case '\n': {break;}
      case '\t': {break;}
      default: {break;}
    }
  }
}

void CompileProgram(Program *p, State *s);

static void ExecuteMacro(Program *p, State *s, const char *name) {
  Program *cur = p;
  while (cur != NULL) {
    for (size_t m = 0; m < cur->m_count; m++) {  // cur->m_count, not p->m_count
      if (strcmp(cur->macro[m].name, name) == 0) {
        CompileProgram(&cur->macro[m], s);
        return;
      }
    }
    cur = cur->parent;
  }
  printf("Runtime error: macro '%s' not found\n", name);
  exit(1);
}

void CompileProgram(Program *p, State *s){
  unsigned sp = 0;
  unsigned stack[STACK_SIZE];
  for (unsigned index = 0; index < p->i_count; index++){
    if (p->instruction[index].kind == INST_CHAR){
      switch(p->instruction[index].as.instruction){
        case '<': {StateLeft(s);break;}
        case '>': {StateRight(s);break;}
        case '+': {StateInc(s);break;}
        case '-': {StateDec(s);break;}
        case '.': {StateOutChar(s);break;}
        case ',': {StateReadChar(s);break;}
        case '%': {StateOutInt(s);break;}
        case ';': {StateReadInt(s);break;}
        case ':': {StateDebug(s);break;}
        case '[': {
          if (StateZero(s)) {
            unsigned depth = 1;
            unsigned j = index + 1;
            for (; j < p->i_count && depth != 0; j++){
              if (p->instruction[j].kind == INST_CHAR){
                if (p->instruction[j].as.instruction == '[') depth++;
                if (p->instruction[j].as.instruction == ']') depth--;
              }
            }
            if (depth != 0) {printf("Error: loop has no matching ]\n"); exit(1);}
            index = j - 1;
          } else {
            if (sp >= STACK_SIZE) { printf("Error: stack overflow\n"); exit(1); }
            stack[sp++] = index;
          }
          break;
        }
        case ']': {
          if (sp == 0) { printf("Error: unmatched ]\n"); exit(1); }
          if (StateZero(s)) {
            sp--;
          } else {
            index = stack[sp - 1];
          }
          break;
        }
      }
    } else {
      ExecuteMacro(p, s, p->instruction[index].as.macro);
    }
  }
}
void FreeProgram(Program *p) {
  if (!p) return;
  for (size_t i = 0; i < p->i_count; i++) {
    if (p->instruction[i].kind == INST_MACRO) {
      free(p->instruction[i].as.macro);
      p->instruction[i].as.macro = NULL;
    }
  }
  free(p->instruction);
  p->instruction = NULL;
  for (size_t i = 0; i < p->m_count; i++) {
    if (p->macro[i].name) {
      free(p->macro[i].name);
      p->macro[i].name = NULL;
    }
    FreeProgram(&p->macro[i]);
  }
  free(p->macro);
  p->macro = NULL;
  if (p->name) {
    free(p->name);
    p->name = NULL;
  }
}

void CPrologue(){
  fprintf(COUT, "#include<stdio.h>\n");
  fprintf(COUT, "#include<string.h>\n");
  fprintf(COUT, "#include<stdlib.h>\n");
  fprintf(COUT, "#define R (p++); (p%%=%d);\n", MAXSIZE);
  fprintf(COUT, "#define L (p+=%d); (p%%=%d);\n", MAXSIZE-1, MAXSIZE);
  fprintf(COUT, "#define I (b[p]++);\n");
  fprintf(COUT, "#define D (b[p]--);\n");
  fprintf(COUT, "#define T (b[p] = getchar());\n");
  fprintf(COUT, "#define O (putchar(b[p] %% 256));\n");
  fprintf(COUT, "#define J (printf(\"%%d\", b[p]));\n");
  fprintf(COUT, "#define K (scanf(\"%%d\", &b[p]));\n");
  fprintf(COUT, "int main() {\n");
  fprintf(COUT, "int p=0;");
  fprintf(COUT, "int b[%d];\n", MAXSIZE);
  fprintf(COUT, "memset(b, 0, sizeof(b));\n");
}

void CEpilogue(){
  fprintf(COUT, "}");
}

int main(int argc, char **argv) {
  if (argc == 1) {printf("Usage : ./compile [src] | -c [out.c]");return 1;}
  if (strlen(argv[1]) == 2 && argv[1][0] == '-' && argv[1][1] == 'c') C = true;
  if (C) COUT = fopen(argv[3], "w");
  if (C) if(!COUT) {printf("Can't find file for C output\n");return 1;}
  if (C) CPrologue();
  Program prog = {0};
  char *code = NULL;
  if (C) ParseFile(argv[2], &code);
  else ParseFile(argv[1], &code);
  ParseCode(&prog, code);
  PrintProgramTree(&prog, 2);
  State s = {0};
  CompileProgram(&prog, &s);
  if (C) CEpilogue();
  if (C) fclose(COUT);
  free(code);
  FreeProgram(&prog);
  return 0;
}
