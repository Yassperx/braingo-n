#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
#include <stdbool.h>

#define DEBUG 1
#define MAXSIZE 100000
#define STACK_SIZE 100000

typedef struct State {
  unsigned p;
  long long b[MAXSIZE];
} State;

void StateRight(State *s){
  s->p++;
  s->p %= MAXSIZE;
}

void StateLeft(State *s){
  s->p--;
  s->p += MAXSIZE;
  s->p %= MAXSIZE;
}

void StateInc(State *s){
  s->b[s->p]++;
}

void StateDec(State *s){
  s->b[s->p]--;
}

void StateRead(State *s){
  s->b[s->p] = getchar();
}

void StateOut(State *s){
  unsigned char c = (unsigned char)(s->b[s->p] % 256);
  putchar(c);
}

bool StateZero(State *s){
  return s->b[s->p] == 0;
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
          j++;
          if (code[j] == '\0') break;
          t -= (code[j] == ')');
          t += (code[j] == '(');
        }
        if (code[t] == '\0') { printf("Expected body end at %zu\n", r); exit(1); }
        i = j + 1;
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
        i = r;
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
      case ' ': {break;}
      case '\n': {break;}
      case '\t': {break;}
      default: {break;}
    }
  }
  p->instruction = malloc(sizeof(Instruction) * p->i_count);
  if (!p->instruction) exit(1);
  p->macro = malloc(sizeof(Program) * p->m_count);
  if (!p->macro) exit(1);
  size_t pm = 0, pi = 0;
  for (int i = 0; code[i] != '\0'; i++) {
    switch (code[i]) {
      case '@': {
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
          j++;
          if (code[j] == '\0') break;
          t -= (code[j] == ')');
          t += (code[j] == '(');
        }
        if (code[t] == '\0') { 
          printf("Expected body end at %zu\n", r); exit(1);
        }
        char *ncode = malloc(sizeof(char) * (j - r + 1));
        if (!ncode) exit(1);
        for (size_t k = r; k < j; k++) {
          ncode[k - r] = code[k];
        }
        ncode[j - r] = '\0';
        bool found = false;
        for (size_t pmm = 0; pmm < pm; pmm++) {
          if (strcmp(p->macro[pmm].name, p->macro[pm].name) == 0) {
            found = true;
            break;
          }
        }
        if (found) {printf("Macro already %s existing\n", p->macro[pm].name); exit(1);}
        ParseCode(&p->macro[pm], ncode);
        i = j + 1;
        pm++;
        free(ncode);
        break;
      }
      case '!': {
        size_t l = i + 1, r = i + 1;
        if (!isalpha(code[r])) { 
          printf("Unknown Token %c at %zu\n", code[r], r); exit(1);
        }
        r++;
        while (isalnum(code[r])) r++;

        i = r;
        p->instruction[pi].as.macro = malloc(sizeof(char) * (r - l + 1));
        if (!p->instruction[pi].as.macro) exit(1);

        for (size_t k = l; k < r; k++) {
          p->instruction[pi].as.macro[k - l] = code[k];
        }
        p->instruction[pi].kind = INST_MACRO;
        p->instruction[pi].as.macro[r - l] = '\0';

        bool found = false;
        for (size_t pmm = 0; pmm < pm; pmm++) {
          if (strcmp(p->macro[pmm].name, p->instruction[pi].as.macro) == 0) {
            found = true;
            break;
          }
        }
        if (!found) { 
          printf("Unknown macro at char %d\n", i); exit(1);
        }
        pi++;
        break;
      }
      case '>': {p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '<': {p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '-': {p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '+': {p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '[': {p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case ']': {p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case '.': {p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case ',': {p->instruction[pi].kind = INST_CHAR; p->instruction[pi++].as.instruction = code[i];break;}
      case ' ': {break;}
      case '\n': {break;}
      case '\t': {break;}
      default: {break;}
    }
  }
}

void CompileProgram(Program *p, State *s){
  unsigned sp = 0;
  unsigned stack[STACK_SIZE];
  for (unsigned index=0; index<p->i_count; index++){
    if (p->instruction[index].kind == INST_CHAR){
      switch(p->instruction[index].as.instruction){
        case '<': {StateLeft(s);break;}
        case '>': {StateRight(s);break;}
        case '+': {StateInc(s);break;}
        case '-': {StateDec(s);break;}
        case '.': {StateOut(s);break;}
        case ',': {StateRead(s);break;}
        case '[': {
          stack[++sp] = index;
          if (StateZero(s)) {
            unsigned depth = 1;
            for (unsigned j = index+1; j < p->i_count; j++){
              if (depth == 0) {index = j;break;}
              if (p->instruction[j].kind == INST_CHAR){
                if (p->instruction[j].as.instruction == '[') depth++;
                if (p->instruction[j].as.instruction == ']') depth--;
              }
            }
            if (depth != 0) {printf("Error, loop has no matching \n"); exit(1);}
            else index++;
            break;
          }
          else break;
        }
        case ']': {
          if (StateZero(s)) {sp--;break;}
          else index = stack[sp];
          break;
        }
      }
    } else {
      ;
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


int main(int argc, char **argv) {
  if (argc == 1) return 0;
  Program prog = {0};
  char *code = NULL;
  ParseFile(argv[1], &code);
  ParseCode(&prog, code);
  State s = {0};
  CompileProgram(&prog, &s);
  free(code);
  FreeProgram(&prog);
  return 0;
}
