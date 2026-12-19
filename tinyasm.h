#ifndef TINYASM_H
#define TINYASM_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint8_t *data; size_t size,capacity; unsigned error_line; char error[192]; } tasm_result;
int tasm_assemble(const char*,tasm_result*);
void tasm_result_free(tasm_result*);
void *tasm_jit_alloc(const tasm_result*);
void tasm_jit_free(void*,size_t);
int tasm_write_elf64(const char*,const tasm_result*);
#ifdef TASM_IMPLEMENTATION
#if !defined(__linux__) || !defined(__x86_64__)
#error tinyasm requires Linux x86-64
#endif
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#define TASM_MAX (1024u*1024u)
#define TASM_NLABEL 512
#define TASM_NFIX 2048
typedef struct{char n[64];size_t p;} lab;
typedef struct{char n[64];size_t p;unsigned line;} fix;
typedef struct{const char*p;unsigned line;tasm_result*r;lab l[TASM_NLABEL];fix f[TASM_NFIX];size_t nl,nf;} ctx;
static uint32_t fnv(const char*s,size_t n){uint32_t h=2166136261u;size_t i;for(i=0;i<n;i++){h^=(uint8_t)s[i];h*=16777619u;}return h;}
static int err(ctx*c,const char*s){c->r->error_line=c->line;snprintf(c->r->error,sizeof c->r->error,"%s",s);return 0;}
static int emit(ctx*c,uint8_t b){if(c->r->size==c->r->capacity)return err(c,"code limit exceeded");c->r->data[c->r->size++]=b;return 1;}
static int u32(ctx*c,uint32_t v){int i;for(i=0;i<4;i++)if(!emit(c,(uint8_t)(v>>(8*i))))return 0;return 1;}
static int u64(ctx*c,uint64_t v){int i;for(i=0;i<8;i++)if(!emit(c,(uint8_t)(v>>(8*i))))return 0;return 1;}
static void ws(ctx*c){while(*c->p==' '||*c->p=='\t'||*c->p=='\r')c->p++;}
static int ident(ctx*c,char*s,size_t z){size_t n=0;ws(c);while((*c->p>='a'&&*c->p<='z')||(*c->p>='A'&&*c->p<='Z')||(*c->p>='0'&&*c->p<='9')||*c->p=='_'||*c->p=='.'){if(n+1>=z)return err(c,"identifier too long");s[n++]=*c->p++;}s[n]=0;return n?1:err(c,"expected identifier");}
static int number(ctx*c,int64_t*v){char*e;long long x;ws(c);errno=0;x=strtoll(c->p,&e,0);if(e==c->p||errno==ERANGE)return err(c,"expected integer");c->p=e;*v=x;return 1;}
static int comma(ctx*c){ws(c);if(*c->p!=',')return err(c,"expected comma");c->p++;return 1;}
static int regid(const char*s){static const char*n[]={"rax","rcx","rdx","rbx","rsp","rbp","rsi","rdi","r8","r9","r10","r11","r12","r13","r14","r15"};int i;for(i=0;i<16;i++)if(!strcmp(s,n[i]))return i;return -1;}
static int rex(ctx*c,int w,int r,int x,int b){uint8_t z=(uint8_t)(0x40|(w?8:0)|(r?4:0)|(x?2:0)|(b?1:0));return z==0x40?1:emit(c,z);}
static int mr(ctx*c,int m,int r,int b){return emit(c,(uint8_t)((m<<6)|((r&7)<<3)|(b&7)));}
static int label(ctx*c,const char*s){size_t i;if(strlen(s)>=64||c->nl==TASM_NLABEL)return err(c,"label table full");for(i=0;i<c->nl;i++)if(!strcmp(c->l[i].n,s))return err(c,"duplicate label");strcpy(c->l[c->nl].n,s);c->l[c->nl++].p=c->r->size;return 1;}
static int ref(ctx*c,const char*s){if(strlen(s)>=64||c->nf==TASM_NFIX)return err(c,"fixup table full");strcpy(c->f[c->nf].n,s);c->f[c->nf].p=c->r->size;c->f[c->nf++].line=c->line;return u32(c,0);}
static int line(ctx*c){
 char a[64],b[64];int x,y;int64_t v;uint32_t h;ws(c);if(!*c->p||*c->p=='\n'||*c->p==';'||*c->p=='#')return 1;
 {const char*q=c->p;if(!ident(c,a,sizeof a))return 0;ws(c);if(*c->p==':'){c->p++;return label(c,a);}c->p=q;}
 if(!ident(c,a,sizeof a))return 0;h=fnv(a,strlen(a));
 if(h==fnv("lea",3)){if(!ident(c,b,sizeof b))return 0;x=regid(b);if(x<0)return err(c,"expected destination GPR");if(!comma(c))return 0;ws(c);if(*c->p!=91)return err(c,"expected [rel label]");c->p++;if(!ident(c,b,sizeof b)||strcmp(b,"rel"))return err(c,"expected rel keyword");if(!ident(c,b,sizeof b))return 0;ws(c);if(*c->p!=93)return err(c,"expected closing bracket");c->p++;return rex(c,1,x>>3,0,0)&&emit(c,0x8d)&&mr(c,0,x,5)&&ref(c,b);}
 if(h==fnv("ret",3))return emit(c,0xc3);if(h==fnv("syscall",7))return emit(c,0x0f)&&emit(c,5);if(h==fnv("nop",3))return emit(c,0x90);
 if(h==fnv("mov",3)||h==fnv("add",3)||h==fnv("sub",3)||h==fnv("xor",3)||h==fnv("and",3)||h==fnv("or",2)||h==fnv("cmp",3)||h==fnv("imul",4)){
  if(!ident(c,b,sizeof b))return 0;x=regid(b);if(x<0)return err(c,"expected GPR");if(!comma(c))return 0;ws(c);
  if(h==fnv("mov",3)&&*c->p>='0'&&*c->p<='9'){if(!number(c,&v))return 0;return rex(c,1,0,0,x>>3)&&emit(c,(uint8_t)(0xb8+(x&7)))&&u64(c,(uint64_t)v);}
  if(!ident(c,b,sizeof b))return 0;y=regid(b);if(y<0)return err(c,"expected source GPR");
  if(h==fnv("mov",3))return rex(c,1,y>>3,0,x>>3)&&emit(c,0x89)&&mr(c,3,y,x);
  if(h==fnv("add",3))return rex(c,1,y>>3,0,x>>3)&&emit(c,1)&&mr(c,3,y,x);
  if(h==fnv("sub",3))return rex(c,1,y>>3,0,x>>3)&&emit(c,0x29)&&mr(c,3,y,x);
  if(h==fnv("xor",3))return rex(c,1,y>>3,0,x>>3)&&emit(c,0x31)&&mr(c,3,y,x);
  if(h==fnv("and",3))return rex(c,1,y>>3,0,x>>3)&&emit(c,0x21)&&mr(c,3,y,x);
  if(h==fnv("or",2))return rex(c,1,y>>3,0,x>>3)&&emit(c,9)&&mr(c,3,y,x);
  if(h==fnv("cmp",3))return rex(c,1,y>>3,0,x>>3)&&emit(c,0x39)&&mr(c,3,y,x);
  return rex(c,1,x>>3,0,y>>3)&&emit(c,0x0f)&&emit(c,0xaf)&&mr(c,3,x,y);
 }
 if(h==fnv("push",4)||h==fnv("pop",3)){if(!ident(c,b,sizeof b))return 0;x=regid(b);if(x<0)return err(c,"expected GPR");return rex(c,0,0,0,x>>3)&&emit(c,(uint8_t)((h==fnv("push",4)?0x50:0x58)+(x&7)));}
 if(h==fnv("jmp",3)||h==fnv("call",4)||h==fnv("je",2)||h==fnv("jne",3)||h==fnv("jg",2)||h==fnv("jl",2)||h==fnv("jge",3)||h==fnv("jle",3)){
  static const char*names[]={"jmp","call","je","jne","jg","jl","jge","jle"};static const uint8_t op[][2]={{0xe9,0},{0xe8,0},{15,132},{15,133},{15,143},{15,140},{15,141},{15,142}};int i;for(i=0;i<8;i++)if(h==fnv(names[i],strlen(names[i])))break;if(!ident(c,b,sizeof b))return 0;if(op[i][1]){if(!emit(c,op[i][0])||!emit(c,op[i][1]))return 0;}else if(!emit(c,op[i][0]))return 0;return ref(c,b);
 }
 if(h==fnv("db",2)||h==fnv("dq",2)){int wide=h==fnv("dq",2);do{ws(c);if(*c->p=='"'){if(wide)return err(c,"dq strings unsupported");c->p++;while(*c->p&&*c->p!='"'){uint8_t z=(uint8_t)*c->p++;if(z=='\\'&&*c->p){z=(uint8_t)*c->p++;if(z=='n')z='\n';else if(z=='t')z='\t';}if(!emit(c,z))return 0;}if(*c->p!='"')return err(c,"unterminated string");c->p++;}else{if(!number(c,&v))return 0;if(wide?!u64(c,(uint64_t)v):!emit(c,(uint8_t)v))return 0;}ws(c);if(*c->p!=',')break;c->p++;}while(1);return 1;}
 return err(c,"unknown mnemonic");
}
int tasm_assemble(const char*s,tasm_result*r){ctx c;size_t i,j;int64_t d;if(!s||!r)return 0;memset(r,0,sizeof*r);r->capacity=TASM_MAX;r->data=malloc(r->capacity);if(!r->data){snprintf(r->error,sizeof r->error,"allocation failed");return 0;}memset(&c,0,sizeof c);c.p=s;c.line=1;c.r=r;while(*c.p){if(!line(&c))goto bad;while(*c.p&&*c.p!='\n'){if(*c.p==';'||*c.p=='#'){while(*c.p&&*c.p!='\n')c.p++;break;}if(*c.p!=' '&&*c.p!='\t'&&*c.p!='\r'){err(&c,"unexpected trailing input");goto bad;}c.p++;}if(*c.p=='\n'){c.p++;c.line++;}}for(i=0;i<c.nf;i++){for(j=0;j<c.nl;j++)if(!strcmp(c.f[i].n,c.l[j].n))break;if(j==c.nl){r->error_line=c.f[i].line;snprintf(r->error,sizeof r->error,"unresolved label: %s",c.f[i].n);goto bad;}d=(int64_t)c.l[j].p-(int64_t)(c.f[i].p+4);if(d<INT32_MIN||d>INT32_MAX){snprintf(r->error,sizeof r->error,"rel32 out of range");goto bad;}{uint32_t z=(uint32_t)(int32_t)d;int k;for(k=0;k<4;k++)r->data[c.f[i].p+k]=(uint8_t)(z>>(8*k));}}return 1;bad:free(r->data);r->data=NULL;return 0;}
void tasm_result_free(tasm_result*r){if(r){free(r->data);memset(r,0,sizeof*r);}}
static int tasm_page_size(size_t *out) {
    long value = sysconf(_SC_PAGESIZE);
    if (value <= 0) return 0;
    *out = (size_t)value;
    return 1;
}
static int tasm_page_round(size_t value, size_t page, size_t *out) {
    size_t remainder;
    if (value == 0 || page == 0) return 0;
    remainder = value % page;
    if (remainder == 0) { *out = value; return 1; }
    if (value > SIZE_MAX - (page - remainder)) return 0;
    *out = value + page - remainder;
    return 1;
}
void *tasm_jit_alloc(const tasm_result *result) {
    size_t page_size, mapped_size;
    void *memory;
    if (!result || !result->data || result->size == 0) return NULL;
    if (!tasm_page_size(&page_size) || !tasm_page_round(result->size, page_size, &mapped_size)) return NULL;
    memory = mmap(NULL, mapped_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) return NULL;
    memcpy(memory, result->data, result->size);
    /* W^X: never leave a JIT page writable and executable at the same time. */
    if (mprotect(memory, mapped_size, PROT_READ | PROT_EXEC) != 0) {
        (void)munmap(memory, mapped_size);
        return NULL;
    }
    return memory;
}
void tasm_jit_free(void *memory, size_t code_size) {
    size_t page_size, mapped_size;
    if (!memory || code_size == 0) return;
    if (!tasm_page_size(&page_size) || !tasm_page_round(code_size, page_size, &mapped_size)) return;
    (void)munmap(memory, mapped_size);
}
int tasm_write_elf64(const char*path,const tasm_result*r){Elf64_Ehdr e;Elf64_Phdr p;int fd;uint8_t z[4096]={0};size_t pad=0x1000-sizeof e-sizeof p,done=0;ssize_t n;if(!path||!r||!r->data)return 0;memset(&e,0,sizeof e);memcpy(e.e_ident,ELFMAG,SELFMAG);e.e_ident[EI_CLASS]=ELFCLASS64;e.e_ident[EI_DATA]=ELFDATA2LSB;e.e_ident[EI_VERSION]=EV_CURRENT;e.e_type=ET_EXEC;e.e_machine=EM_X86_64;e.e_version=EV_CURRENT;e.e_entry=0x401000;e.e_phoff=sizeof e;e.e_ehsize=sizeof e;e.e_phentsize=sizeof p;e.e_phnum=1;memset(&p,0,sizeof p);p.p_type=PT_LOAD;p.p_flags=PF_R|PF_X;p.p_vaddr=p.p_paddr=0x400000;p.p_filesz=p.p_memsz=0x1000+r->size;p.p_align=0x1000;fd=open(path,O_WRONLY|O_CREAT|O_TRUNC,0755);if(fd<0)return 0;if(write(fd,&e,sizeof e)!=(ssize_t)sizeof e||write(fd,&p,sizeof p)!=(ssize_t)sizeof p)goto fail;while(pad){size_t q=pad>sizeof z?sizeof z:pad;if(write(fd,z,q)!=(ssize_t)q)goto fail;pad-=q;}while(done<r->size){n=write(fd,r->data+done,r->size-done);if(n<=0)goto fail;done+=(size_t)n;}if(fchmod(fd,0755)||close(fd))return 0;return 1;fail:close(fd);return 0;}
#endif
#endif
