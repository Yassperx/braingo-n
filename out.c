#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#define R (p++); (p%=10000);
#define L (p+=9999); (p%=10000);
#define I (b[p]++);
#define D (b[p]--);
#define T (b[p] = getchar());
#define O (putchar(b[p] % 256));
#define J (printf("%d", b[p]));
#define K (scanf("%d", &b[p]));
int main() {
int p=0;int b[10000];
memset(b, 0, sizeof(b));
R K R R I I L L R R R J I I I I I I I I I I O }