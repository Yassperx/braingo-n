#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#define R (p++); (p%=100000);
#define L (p+=99999); (p%=100000);
#define I (b[p]++);
#define D (b[p]--);
#define T (b[p] = getchar());
#define O (putchar(b[p] % 256));
int main() {
int p=0;int b[100000];
memset(b, 0, sizeof(b));
I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I O D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I I O D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D D I I I I I I I I I I O }