#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec*1e-3;}static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
int main(void){static uint32_t T[256];for(uint32_t i=0;i<256;i++){uint32_t c=i;for(int k=0;k<8;k++)c=c&1?0xEDB88320u^(c>>1):c>>1;T[i]=c;}for(int mb=2;mb<=8;mb*=2){size_t n=(size_t)mb<<20;unsigned char*a=malloc(n),*b=malloc(n);memset(a,7,n);memset(b,1,n);double m[31],c[31];uint32_t s=0;for(int r=0;r<31;r++){a[r]=r;double t=now();memcpy(b,a,n);m[r]=now()-t;t=now();uint32_t q=~0u;for(size_t i=0;i<n;i++)q=T[(q^b[i])&255]^(q>>8);s^=q;c[r]=now()-t;}qsort(m,31,8,cmp);qsort(c,31,8,cmp);printf("%d MiB: memcpy snapshot %.0f us, bytewise CRC32 %.0f us (%08x)\n",mb,m[15],c[15],s);}}
