// per-tick events: malloc/free each vs arena reset vs pool. ./alloc <mode> <N>; retains objects for the tick only
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e6+t.tv_nsec*1e-3;}
typedef struct{float x,y;int kind,id;char pay[32];}Ev;static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
int main(int c,char**v){int k=!strcmp(v[1],"malloc")?0:!strcmp(v[1],"arena")?1:2,N=atoi(v[2]);Ev**L=malloc(N*sizeof*L);char*A=malloc((size_t)N*64);Ev*P=malloc(N*sizeof*P);memset(A,1,(size_t)N*64);memset(P,1,N*sizeof*P);double s=0;enum{R=4001};static double a[R];
 for(int r=-500;r<R;r++){double t0=now();size_t o=0;for(int i=0;i<N;i++){Ev*e;if(k==0)e=malloc(sizeof(Ev)+(i&3)*16);else if(k==1){e=(Ev*)(A+o);o+=64;}else e=P+i;e->x=i;e->y=r;e->kind=(i+r)&7;e->id=i;L[i]=e;}for(int i=0;i<N;i++)if(L[i]->kind)s+=L[i]->x*.5f+L[i]->y;if(k==0)for(int i=0;i<N;i++)free(L[(i*7919L)%N]);double t1=now();if(r>=0)a[r]=t1-t0;}
 qsort(a,R,8,cmp);printf("%.3f %.3f %.3f %.0f\n",a[R/2],a[R*99/100],a[R-1],s);}
