#define _GNU_SOURCE
#define TASM_IMPLEMENTATION
#include "tinyasm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static char*readsrc(const char*p){FILE*f=fopen(p,"rb");long n;char*s;if(!f)return NULL;if(fseek(f,0,SEEK_END)||(n=ftell(f))<0||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}s=malloc((size_t)n+1);if(!s){fclose(f);return NULL;}if(fread(s,1,(size_t)n,f)!=(size_t)n){free(s);fclose(f);return NULL;}s[n]=0;fclose(f);return s;}
static int bench(void){const char*s="mov rax,42\nmov rbx,1\nadd rax,rbx\nret\n";unsigned i;clock_t a=clock(),b;tasm_result r;for(i=0;i<100000;i++){if(!tasm_assemble(s,&r)){fprintf(stderr,"%s\n",r.error);return 1;}tasm_result_free(&r);}b=clock();{double sec=(double)(b-a)/CLOCKS_PER_SEC,mb=(double)strlen(s)*100000/1048576.0;printf("%.2f MB / %.3f s = %.2f MB/s\n",mb,sec,sec?mb/sec:0.0);}return 0;}
int main(int ac,char**av){char*s;tasm_result r;int ok;if(ac==2&&!strcmp(av[1],"--bench"))return bench();if(ac!=3){fprintf(stderr,"usage: tasm <input.asm> <output_elf> | --bench\n");return 2;}s=readsrc(av[1]);if(!s){perror(av[1]);return 1;}ok=tasm_assemble(s,&r);free(s);if(!ok){fprintf(stderr,"%u: %s\n",r.error_line,r.error);return 1;}ok=tasm_write_elf64(av[2],&r);if(!ok)perror(av[2]);tasm_result_free(&r);return ok?0:1;}
