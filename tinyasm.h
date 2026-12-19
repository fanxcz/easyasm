#ifndef TINYASM_H
#define TINYASM_H

#define TASM_API_VERSION 3u

#if defined(_WIN32) && defined(TASM_BUILD_SHARED)
#  define TASM_API __declspec(dllexport)
#elif defined(_WIN32) && defined(TASM_USE_SHARED)
#  define TASM_API __declspec(dllimport)
#elif defined(__GNUC__) && __GNUC__ >= 4
#  define TASM_API __attribute__((visibility("default")))
#else
#  define TASM_API
#endif
#include <stddef.h>
#include <stdint.h>
typedef struct { char name[64]; size_t offset; unsigned global; } tasm_object_symbol;
typedef struct { char name[64]; size_t offset; unsigned line; } tasm_object_relocation;
typedef struct {
    tasm_object_symbol *symbols;
    size_t symbol_count;
    tasm_object_relocation *relocations;
    size_t relocation_count;
} tasm_object_info;
typedef struct {
    uint8_t *data;
    size_t size,capacity;
    unsigned error_line;
    char error[192];
    tasm_object_info *object;
} tasm_result;
TASM_API unsigned tasm_api_version(void);
TASM_API int tasm_assemble(const char*,tasm_result*);
TASM_API int tasm_assemble_object(const char*,tasm_result*);
TASM_API void tasm_result_free(tasm_result*);
TASM_API void *tasm_jit_alloc(const tasm_result*);
TASM_API void tasm_jit_free(void*,size_t);
TASM_API int tasm_write_elf64(const char*,const tasm_result*);
TASM_API int tasm_write_elf64_object(const char*,const tasm_result*);
#ifdef TASM_IMPLEMENTATION
unsigned tasm_api_version(void) { return TASM_API_VERSION; }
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
#define TASM_HASH_MOV 0xD19E5C79u
#define TASM_HASH_ADD 0x3B391274u
#define TASM_HASH_SUB 0xDC4E3915u
#define TASM_HASH_XOR 0xCC6BDB7Eu
#define TASM_HASH_AND 0x0F29C2A6u
#define TASM_HASH_OR 0x5D342984u
#define TASM_HASH_CMP 0x0A927767u
#define TASM_HASH_IMUL 0xC40BA802u
#define TASM_HASH_LEA 0x3D6AE611u
#define TASM_HASH_RET 0x30F467ACu
#define TASM_HASH_SYSCALL 0xF1D2C19Au
#define TASM_HASH_NOP 0x25B1963Eu
#define TASM_HASH_PUSH 0x876FFFDDu
#define TASM_HASH_POP 0x51335FD0u
#define TASM_HASH_JMP 0xC3CF89C0u
#define TASM_HASH_CALL 0xB3F184A9u
#define TASM_HASH_JE 0x683F73C8u
#define TASM_HASH_JNE 0xC8D64D64u
#define TASM_HASH_JG 0x6A3F76EEu
#define TASM_HASH_JL 0x613F68C3u
#define TASM_HASH_JGE 0xCCE79CD1u
#define TASM_HASH_JLE 0xBCD1BD52u
#define TASM_HASH_DB 0x571CC6C3u
#define TASM_HASH_DQ 0x481CAF26u
#define TASM_HASH_DIV 0xE562AB48u
#define TASM_HASH_MOVB 0x174AFE81u
#define TASM_HASH_MOVZX 0xA3D337D3u
typedef struct{char n[64];size_t p;} lab;
typedef struct{char n[64];size_t p;unsigned line;} fix;
typedef struct{const char*p;unsigned line;tasm_result*r;lab l[TASM_NLABEL];fix f[TASM_NFIX];char globals[TASM_NLABEL][64];char externs[TASM_NFIX][64];size_t nl,nf,ng,nx;} ctx;
static uint32_t fnv(const char*s,size_t n){uint32_t h=2166136261u;size_t i;for(i=0;i<n;i++){h^=(uint8_t)s[i];h*=16777619u;}return h;}
static int err(ctx*c,const char*s){c->r->error_line=c->line;snprintf(c->r->error,sizeof c->r->error,"%s",s);return 0;}
static int emit(ctx*c,uint8_t b){if(c->r->size==c->r->capacity)return err(c,"code limit exceeded");c->r->data[c->r->size++]=b;return 1;}
static int u32(ctx*c,uint32_t v){int i;for(i=0;i<4;i++)if(!emit(c,(uint8_t)(v>>(8*i))))return 0;return 1;}
static int u64(ctx*c,uint64_t v){int i;for(i=0;i<8;i++)if(!emit(c,(uint8_t)(v>>(8*i))))return 0;return 1;}
static void ws(ctx*c){while(*c->p==' '||*c->p=='\t'||*c->p=='\r')c->p++;}
static int ident(ctx*c,char*s,size_t z){size_t n=0;ws(c);while((*c->p>='a'&&*c->p<='z')||(*c->p>='A'&&*c->p<='Z')||(*c->p>='0'&&*c->p<='9')||*c->p=='_'||*c->p=='.'){if(n+1>=z)return err(c,"identifier too long");s[n++]=*c->p++;}s[n]=0;return n?1:err(c,"expected identifier");}
static int number(ctx*c,int64_t*v){char*e;long long x;ws(c);errno=0;x=strtoll(c->p,&e,0);if(e==c->p||errno==ERANGE)return err(c,"expected integer");c->p=e;*v=x;return 1;}
static int comma(ctx*c){ws(c);if(*c->p!=',')return err(c,"expected comma");c->p++;return 1;}
static int reg8id(const char*s){static const char*n[]={"al","cl","dl","bl","spl","bpl","sil","dil","r8b","r9b","r10b","r11b","r12b","r13b","r14b","r15b"};int i;for(i=0;i<16;i++)if(!strcmp(s,n[i]))return i;return -1;}
static int regid(const char*s){static const char*n[]={"rax","rcx","rdx","rbx","rsp","rbp","rsi","rdi","r8","r9","r10","r11","r12","r13","r14","r15"};int i;for(i=0;i<16;i++)if(!strcmp(s,n[i]))return i;return -1;}
static int rex(ctx*c,int w,int r,int x,int b){uint8_t z=(uint8_t)(0x40|(w?8:0)|(r?4:0)|(x?2:0)|(b?1:0));return z==0x40?1:emit(c,z);}
static int mr(ctx*c,int m,int r,int b){return emit(c,(uint8_t)((m<<6)|((r&7)<<3)|(b&7)));}
static int label(ctx*c,const char*s){size_t i;if(strlen(s)>=64||c->nl==TASM_NLABEL)return err(c,"label table full");for(i=0;i<c->nl;i++)if(!strcmp(c->l[i].n,s))return err(c,"duplicate label");strcpy(c->l[c->nl].n,s);c->l[c->nl++].p=c->r->size;return 1;}
static int add_decl(ctx*c,char names[][64],size_t *count,size_t limit,const char *name,const char *message){size_t i;if(strlen(name)>=64||*count>=limit)return err(c,message);for(i=0;i<*count;i++)if(!strcmp(names[i],name))return 1;strcpy(names[(*count)++],name);return 1;}
static int is_declared(char names[][64],size_t count,const char *name){size_t i;for(i=0;i<count;i++)if(!strcmp(names[i],name))return 1;return 0;}
static int ref(ctx*c,const char*s){if(strlen(s)>=64||c->nf==TASM_NFIX)return err(c,"fixup table full");strcpy(c->f[c->nf].n,s);c->f[c->nf].p=c->r->size;c->f[c->nf++].line=c->line;return u32(c,0);}
typedef struct {
 int base,index,scale;
 int has_base,has_index,rip_relative;
 int64_t displacement;
 char symbol[64];
} tasm_mem;

static int parse_mem(ctx *c,tasm_mem *m) {
 char token[64];
 int sign=1,reg,saw_term=0;
 memset(m,0,sizeof *m);
 m->base=m->index=-1;
 m->scale=1;
 ws(c);
 if(*c->p!='[') return err(c,"expected '[' memory operand");
 c->p++;
 for(;;) {
  int64_t value;
  ws(c);
  if(*c->p==']') { c->p++; break; }
  if(*c->p=='+') { sign=1; c->p++; ws(c); }
  else if(*c->p=='-') { sign=-1; c->p++; ws(c); }
  if(((*c->p>='a'&&*c->p<='z')||(*c->p>='A'&&*c->p<='Z')||*c->p=='_')) {
   if(!ident(c,token,sizeof token)) return 0;
   if(!strcmp(token,"rel")) {
    if(saw_term||sign<0||m->has_base||m->has_index||m->displacement)
     return err(c,"RIP-relative label must be the only memory term");
    if(!ident(c,m->symbol,sizeof m->symbol)) return 0;
    m->rip_relative=1;
    ws(c);
    if(*c->p!=']') return err(c,"expected ']' after RIP-relative label");
    c->p++;
    return 1;
   }
   reg=regid(token);
   if(reg<0) return err(c,"unknown register in memory operand");
   ws(c);
   if(*c->p=='*') {
    int64_t scale;
    if(sign<0) return err(c,"negative index register is invalid");
    c->p++;
    if(!number(c,&scale)) return 0;
    if(scale!=1&&scale!=2&&scale!=4&&scale!=8)
     return err(c,"SIB scale must be 1, 2, 4, or 8");
    if(m->has_index) return err(c,"multiple index registers");
    m->index=reg; m->has_index=1; m->scale=(int)scale;
   } else if(!m->has_base&&!m->has_index) {
    if(sign<0) return err(c,"negative base register is invalid");
    m->base=reg; m->has_base=1;
   } else if(m->has_base&&!m->has_index) {
    if(sign<0) return err(c,"negative index register is invalid");
    m->index=reg; m->has_index=1;
   } else return err(c,"too many registers in memory operand");
  } else {
   if(!number(c,&value)) return 0;
   if(sign<0) {
    if(value==INT64_MIN) return err(c,"memory displacement overflow");
    value=-value;
   }
   if((value>0&&m->displacement>INT64_MAX-value)||
      (value<0&&m->displacement<INT64_MIN-value))
    return err(c,"memory displacement overflow");
   m->displacement+=value;
  }
  sign=1;
  saw_term=1;
  ws(c);
  if(*c->p==']') { c->p++; break; }
  if(*c->p!='+'&&*c->p!='-')
   return err(c,"expected '+', '-', or ']' in memory operand");
 }
 if(!saw_term) return err(c,"empty memory operand");
 if(m->rip_relative) return 1;
 if(m->has_index&&(m->index&7)==4&&(m->index>>3)==0)
  return err(c,"rsp cannot be used as an index (r12 is valid)");
 if(m->displacement<INT32_MIN||m->displacement>INT32_MAX)
  return err(c,"memory displacement is outside signed 32-bit range");
 return 1;
}

static int emit_memory(ctx *c,int opcode,int reg_field,const tasm_mem *m,int wide) {
 int mod,rm,need_sib,base_low,scale_bits=0;
 int rex_x=m->has_index?(m->index>>3):0;
 int rex_b=m->has_base?(m->base>>3):0;
 int64_t d=m->displacement;
 if(m->rip_relative)
  return rex(c,1,reg_field>>3,0,0)&&emit(c,(uint8_t)opcode)&&
         mr(c,0,reg_field,5)&&ref(c,m->symbol);
 if(!m->has_base) { mod=0; rm=4; need_sib=1; }
 else {
  base_low=m->base&7;
  need_sib=m->has_index||base_low==4;
  if(d==0&&base_low!=5) mod=0;
  else if(d>=INT8_MIN&&d<=INT8_MAX) mod=1;
  else mod=2;
  rm=need_sib?4:base_low;
  if(mod==0&&base_low==5) mod=1;
 }
 if(!rex(c,wide,reg_field>>3,rex_x,rex_b)||
    !emit(c,(uint8_t)opcode)||!mr(c,mod,reg_field,rm)) return 0;
 if(need_sib) {
  int base=m->has_base?(m->base&7):5;
  int index=m->has_index?(m->index&7):4;
  if(m->scale==2) scale_bits=1;
  else if(m->scale==4) scale_bits=2;
  else if(m->scale==8) scale_bits=3;
  if(!emit(c,(uint8_t)((scale_bits<<6)|(index<<3)|base))) return 0;
 }
 if(!m->has_base||mod==2) return u32(c,(uint32_t)d);
 if(mod==1) return emit(c,(uint8_t)d);
 return 1;
}
static int line(ctx*c){
 char a[64],b[64];int x,y;int64_t v;uint32_t h;ws(c);if(!*c->p||*c->p=='\n'||*c->p==';'||*c->p=='#')return 1;
 {const char*q=c->p;if(!ident(c,a,sizeof a))return 0;ws(c);if(*c->p==':'){c->p++;return label(c,a);}c->p=q;}
 if(!ident(c,a,sizeof a)) return 0;
 h=fnv(a,strlen(a));
 if(!strcmp(a,".global")||!strcmp(a,".globl")){if(!ident(c,b,sizeof b))return 0;return add_decl(c,c->globals,&c->ng,TASM_NLABEL,b,"global symbol table full");}
 if(!strcmp(a,".extern")){if(!ident(c,b,sizeof b))return 0;return add_decl(c,c->externs,&c->nx,TASM_NFIX,b,"external symbol table full");}
 if(h==TASM_HASH_LEA){tasm_mem mem;if(!ident(c,b,sizeof b))return 0;x=regid(b);if(x<0)return err(c,"expected destination GPR");if(!comma(c)||!parse_mem(c,&mem))return 0;return emit_memory(c,0x8d,x,&mem,1);}
 if(h==TASM_HASH_MOVB){
  tasm_mem mem;
  if(!ident(c,b,sizeof b)||strcmp(b,"byte"))return err(c,"expected byte memory width");
  if(!parse_mem(c,&mem)||!comma(c)||!ident(c,b,sizeof b))return 0;
  y=reg8id(b);
  if(y<0||y>=4||y>=8)return err(c,"movb currently accepts al, cl, dl, or bl");
  return emit_memory(c,0x88,y,&mem,0);
 }
 if(h==TASM_HASH_MOVZX){
  tasm_mem mem;
  if(!ident(c,b,sizeof b))return 0;
  x=regid(b);if(x<0)return err(c,"expected destination GPR");
  if(!comma(c)||!ident(c,b,sizeof b)||strcmp(b,"byte")||!parse_mem(c,&mem))return 0;
  /* MOVZX r64, r/m8: REX.W 0F B6 /r, followed by the normal memory address. */
  {
   int mod,rm,need_sib,base_low,scale_bits=0;
   int rex_x=mem.has_index?(mem.index>>3):0;
   int rex_b=mem.has_base?(mem.base>>3):0;
   int64_t d=mem.displacement;
   if(mem.rip_relative)return err(c,"movzx RIP-relative memory form is not supported");
   if(!mem.has_base){mod=0;rm=4;need_sib=1;}
   else{
    base_low=mem.base&7;need_sib=mem.has_index||base_low==4;
    if(d==0&&base_low!=5)mod=0;
    else if(d>=INT8_MIN&&d<=INT8_MAX)mod=1;
    else mod=2;
    rm=need_sib?4:base_low;
    if(mod==0&&base_low==5)mod=1;
   }
   if(!rex(c,1,x>>3,rex_x,rex_b)||!emit(c,0x0f)||!emit(c,0xb6)||!mr(c,mod,x,rm))return 0;
   if(need_sib){
    int base=mem.has_base?(mem.base&7):5;
    int index=mem.has_index?(mem.index&7):4;
    if(mem.scale==2)scale_bits=1;else if(mem.scale==4)scale_bits=2;else if(mem.scale==8)scale_bits=3;
    if(!emit(c,(uint8_t)((scale_bits<<6)|(index<<3)|base)))return 0;
   }
   if(!mem.has_base||mod==2)return u32(c,(uint32_t)d);
   if(mod==1)return emit(c,(uint8_t)d);
   return 1;
  }
 }
 if(h==TASM_HASH_DIV){
  if(!ident(c,b,sizeof b))return 0;
  x=regid(b);if(x<0)return err(c,"expected 64-bit divisor register");
  return rex(c,1,0,0,x>>3)&&emit(c,0xf7)&&mr(c,3,6,x);
 }
 if(h==TASM_HASH_RET) return emit(c,0xc3);
 if(h==TASM_HASH_SYSCALL) return emit(c,0x0f)&&emit(c,5);
 if(h==TASM_HASH_NOP) return emit(c,0x90);
 if(h==TASM_HASH_MOV){
  tasm_mem mem;
  ws(c);
  if(*c->p=='[') {
   if(!parse_mem(c,&mem)||!comma(c)||!ident(c,b,sizeof b)) return 0;
   y=regid(b); if(y<0) return err(c,"expected source GPR");
   return emit_memory(c,0x89,y,&mem,1);
  }
  if(!ident(c,b,sizeof b)) return 0;
  x=regid(b); if(x<0) return err(c,"expected destination GPR");
  if(!comma(c)) return 0;
  ws(c);
  if(*c->p=='[') {
   if(!parse_mem(c,&mem)) return 0;
   return emit_memory(c,0x8b,x,&mem,1);
  }
  if((*c->p>='0'&&*c->p<='9')||*c->p=='-') {
   if(!number(c,&v)) return 0;
   return rex(c,1,0,0,x>>3)&&emit(c,(uint8_t)(0xb8+(x&7)))&&u64(c,(uint64_t)v);
  }
  if(!ident(c,b,sizeof b)) return 0;
  y=regid(b); if(y<0) return err(c,"expected source GPR");
  return rex(c,1,y>>3,0,x>>3)&&emit(c,0x89)&&mr(c,3,y,x);
 }
 if(h==TASM_HASH_ADD||h==TASM_HASH_SUB||h==TASM_HASH_XOR||h==TASM_HASH_AND||h==TASM_HASH_OR||h==TASM_HASH_CMP||h==TASM_HASH_IMUL){
  if(!ident(c,b,sizeof b)) return 0;
  x=regid(b);
  if(x<0) return err(c,"expected GPR");
  if(!comma(c)) return 0;
  ws(c);
  if((*c->p>='0'&&*c->p<='9')||*c->p=='-'){
   int extension=-1;
   if(!number(c,&v))return 0;
   if(h==TASM_HASH_MOV)return rex(c,1,0,0,x>>3)&&emit(c,(uint8_t)(0xb8+(x&7)))&&u64(c,(uint64_t)v);
   if(h==TASM_HASH_IMUL){
    if(v<INT32_MIN||v>INT32_MAX)return err(c,"imul immediate out of signed 32-bit range");
    if (v >= INT8_MIN && v <= INT8_MAX)
     return rex(c,1,x>>3,0,x>>3)&&emit(c,0x6b)&&mr(c,3,x,x)&&emit(c,(uint8_t)v);
    return rex(c,1,x>>3,0,x>>3)&&emit(c,0x69)&&mr(c,3,x,x)&&u32(c,(uint32_t)v);
   }
   if(h==TASM_HASH_ADD)extension=0;
   else if(h==TASM_HASH_OR)extension=1;
   else if(h==TASM_HASH_AND)extension=4;
   else if(h==TASM_HASH_SUB)extension=5;
   else if(h==TASM_HASH_XOR)extension=6;
   else if(h==TASM_HASH_CMP)extension=7;
   if(extension<0)return err(c,"immediate form is not supported for this instruction");
   if(v<INT32_MIN||v>INT32_MAX)return err(c,"ALU immediate out of signed 32-bit range");
   if(v>=INT8_MIN&&v<=INT8_MAX)
    return rex(c,1,0,0,x>>3)&&emit(c,0x83)&&mr(c,3,extension,x)&&emit(c,(uint8_t)v);
   return rex(c,1,0,0,x>>3)&&emit(c,0x81)&&mr(c,3,extension,x)&&u32(c,(uint32_t)v);
  }
  if(!ident(c,b,sizeof b)) return 0;
  y=regid(b);
  if(y<0) return err(c,"expected source GPR");
  if(h==TASM_HASH_MOV)return rex(c,1,y>>3,0,x>>3)&&emit(c,0x89)&&mr(c,3,y,x);
  if(h==TASM_HASH_ADD)return rex(c,1,y>>3,0,x>>3)&&emit(c,1)&&mr(c,3,y,x);
  if(h==TASM_HASH_SUB)return rex(c,1,y>>3,0,x>>3)&&emit(c,0x29)&&mr(c,3,y,x);
  if(h==TASM_HASH_XOR)return rex(c,1,y>>3,0,x>>3)&&emit(c,0x31)&&mr(c,3,y,x);
  if(h==TASM_HASH_AND)return rex(c,1,y>>3,0,x>>3)&&emit(c,0x21)&&mr(c,3,y,x);
  if(h==TASM_HASH_OR)return rex(c,1,y>>3,0,x>>3)&&emit(c,9)&&mr(c,3,y,x);
  if(h==TASM_HASH_CMP)return rex(c,1,y>>3,0,x>>3)&&emit(c,0x39)&&mr(c,3,y,x);
  return rex(c,1,x>>3,0,y>>3)&&emit(c,0x0f)&&emit(c,0xaf)&&mr(c,3,x,y);
 }
 if(h==TASM_HASH_PUSH||h==TASM_HASH_POP){if(!ident(c,b,sizeof b))return 0;x=regid(b);if(x<0)return err(c,"expected GPR");return rex(c,0,0,0,x>>3)&&emit(c,(uint8_t)((h==TASM_HASH_PUSH?0x50:0x58)+(x&7)));}
 if(h==TASM_HASH_JMP||h==TASM_HASH_CALL||h==TASM_HASH_JE||h==TASM_HASH_JNE||h==TASM_HASH_JG||h==TASM_HASH_JL||h==TASM_HASH_JGE||h==TASM_HASH_JLE){
  static const char*names[]={"jmp","call","je","jne","jg","jl","jge","jle"};static const uint8_t op[][2]={{0xe9,0},{0xe8,0},{15,132},{15,133},{15,143},{15,140},{15,141},{15,142}};int i;for(i=0;i<8;i++)if(h==fnv(names[i],strlen(names[i])))break;if(!ident(c,b,sizeof b))return 0;if(op[i][1]){if(!emit(c,op[i][0])||!emit(c,op[i][1]))return 0;}else if(!emit(c,op[i][0]))return 0;return ref(c,b);
 }
 if(h==TASM_HASH_DB||h==TASM_HASH_DQ){int wide=h==TASM_HASH_DQ;do{ws(c);if(*c->p=='"'){if(wide)return err(c,"dq strings unsupported");c->p++;while(*c->p&&*c->p!='"'){uint8_t z=(uint8_t)*c->p++;if(z=='\\'&&*c->p){z=(uint8_t)*c->p++;if(z=='n')z='\n';else if(z=='t')z='\t';}if(!emit(c,z))return 0;}if(*c->p!='"')return err(c,"unterminated string");c->p++;}else{if(!number(c,&v))return 0;if(wide?!u64(c,(uint64_t)v):!emit(c,(uint8_t)v))return 0;}ws(c);if(*c->p!=',')break;c->p++;}while(1);return 1;}
 return err(c,"unknown mnemonic");
}
static int tasm_assemble_mode(const char*s,tasm_result*r,int object_mode){
 ctx c;size_t i,j;int64_t d;
 if(!s||!r)return 0;
 memset(r,0,sizeof*r);r->capacity=TASM_MAX;r->data=malloc(r->capacity);
 if(!r->data){snprintf(r->error,sizeof r->error,"allocation failed");return 0;}
 memset(&c,0,sizeof c);c.p=s;c.line=1;c.r=r;
 while(*c.p){
  if(!line(&c))goto bad;
  while(*c.p&&*c.p!='\n'){
   if(*c.p==';'||*c.p=='#'){while(*c.p&&*c.p!='\n')c.p++;break;}
   if(*c.p!=' '&&*c.p!='\t'&&*c.p!='\r'){err(&c,"unexpected trailing input");goto bad;}
   c.p++;
  }
  if(*c.p=='\n'){c.p++;c.line++;}
 }
 for(i=0;i<c.ng;i++){
  for(j=0;j<c.nl;j++)if(!strcmp(c.globals[i],c.l[j].n))break;
  if(j==c.nl){snprintf(r->error,sizeof r->error,"global symbol not defined: %s",c.globals[i]);goto bad;}
 }
 for(i=0;i<c.nf;i++){
  for(j=0;j<c.nl;j++)if(!strcmp(c.f[i].n,c.l[j].n))break;
  if(j!=c.nl){
   d=(int64_t)c.l[j].p-(int64_t)(c.f[i].p+4);
   if(d<INT32_MIN||d>INT32_MAX){r->error_line=c.f[i].line;snprintf(r->error,sizeof r->error,"rel32 out of range");goto bad;}
   {uint32_t z=(uint32_t)(int32_t)d;int k;for(k=0;k<4;k++)r->data[c.f[i].p+k]=(uint8_t)(z>>(8*k));}
  }else if(!object_mode||!is_declared(c.externs,c.nx,c.f[i].n)){
   r->error_line=c.f[i].line;snprintf(r->error,sizeof r->error,"unresolved label (declare .extern for object output): %s",c.f[i].n);goto bad;
  }
 }
 if(object_mode){
  size_t unresolved=0;
  tasm_object_info *info=(tasm_object_info*)calloc(1,sizeof *info);
  if(!info){snprintf(r->error,sizeof r->error,"object metadata allocation failed");goto bad;}
  if(c.nl){info->symbols=(tasm_object_symbol*)calloc(c.nl,sizeof *info->symbols);if(!info->symbols){free(info);snprintf(r->error,sizeof r->error,"symbol metadata allocation failed");goto bad;}}
  for(i=0;i<c.nl;i++){
   strcpy(info->symbols[i].name,c.l[i].n);
   info->symbols[i].offset=c.l[i].p;
   info->symbols[i].global=is_declared(c.globals,c.ng,c.l[i].n)?1u:0u;
  }
  info->symbol_count=c.nl;
  for(i=0;i<c.nf;i++){for(j=0;j<c.nl;j++)if(!strcmp(c.f[i].n,c.l[j].n))break;if(j==c.nl)unresolved++;}
  if(unresolved){info->relocations=(tasm_object_relocation*)calloc(unresolved,sizeof *info->relocations);if(!info->relocations){free(info->symbols);free(info);snprintf(r->error,sizeof r->error,"relocation metadata allocation failed");goto bad;}}
  for(i=0,j=0;i<c.nf;i++){
   size_t k;for(k=0;k<c.nl;k++)if(!strcmp(c.f[i].n,c.l[k].n))break;
   if(k==c.nl){strcpy(info->relocations[j].name,c.f[i].n);info->relocations[j].offset=c.f[i].p;info->relocations[j].line=c.f[i].line;j++;}
  }
  info->relocation_count=unresolved;r->object=info;
 }
 return 1;
bad:
 free(r->data);r->data=NULL;r->size=0;
 if(r->object){free(r->object->symbols);free(r->object->relocations);free(r->object);r->object=NULL;}
 return 0;
}
int tasm_assemble(const char*s,tasm_result*r){return tasm_assemble_mode(s,r,0);}
int tasm_assemble_object(const char*s,tasm_result*r){return tasm_assemble_mode(s,r,1);}
void tasm_result_free(tasm_result*r){if(r){free(r->data);if(r->object){free(r->object->symbols);free(r->object->relocations);free(r->object);}memset(r,0,sizeof*r);}}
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
static int tasm_write_all(int fd,const void *buffer,size_t size) {
    const uint8_t *bytes=(const uint8_t *)buffer;
    while(size) {
        ssize_t written=write(fd,bytes,size);
        if(written<0&&errno==EINTR) continue;
        if(written<=0) return 0;
        bytes+=(size_t)written;
        size-=(size_t)written;
    }
    return 1;
}

int tasm_write_elf64(const char *path,const tasm_result *result) {
    Elf64_Ehdr header;
    Elf64_Phdr segment;
    static const uint8_t zeroes[4096]={0};
    const size_t header_region=0x1000;
    size_t padding;
    int fd;
    int ok=0;

    if(!path||!result||!result->data||result->size==0||result->size>TASM_MAX||
       sizeof header+sizeof segment>header_region||
       result->size>SIZE_MAX-header_region)
        return 0;

    memset(&header,0,sizeof header);
    memcpy(header.e_ident,ELFMAG,SELFMAG);
    header.e_ident[EI_CLASS]=ELFCLASS64;
    header.e_ident[EI_DATA]=ELFDATA2LSB;
    header.e_ident[EI_VERSION]=EV_CURRENT;
    header.e_type=ET_EXEC;
    header.e_machine=EM_X86_64;
    header.e_version=EV_CURRENT;
    header.e_entry=0x401000;
    header.e_phoff=sizeof header;
    header.e_ehsize=sizeof header;
    header.e_phentsize=sizeof segment;
    header.e_phnum=1;

    memset(&segment,0,sizeof segment);
    segment.p_type=PT_LOAD;
    segment.p_flags=PF_R|PF_X;
    segment.p_offset=0;
    segment.p_vaddr=segment.p_paddr=0x400000;
    segment.p_filesz=segment.p_memsz=header_region+result->size;
    segment.p_align=0x1000;

    fd=open(path,O_WRONLY|O_CREAT|O_TRUNC,0755);
    if(fd<0) return 0;

    padding=header_region-sizeof header-sizeof segment;
    if(!tasm_write_all(fd,&header,sizeof header)||
       !tasm_write_all(fd,&segment,sizeof segment))
        goto done;

    while(padding) {
        size_t chunk=padding<sizeof zeroes?padding:sizeof zeroes;
        if(!tasm_write_all(fd,zeroes,chunk)) goto done;
        padding-=chunk;
    }
    if(!tasm_write_all(fd,result->data,result->size)) goto done;
    if(fchmod(fd,0755)!=0) goto done;
    ok=1;

done:
    if(close(fd)!=0) ok=0;
    return ok;
}

static size_t tasm_align_up(size_t value,size_t alignment) {
    size_t remainder=value%alignment;
    if(remainder==0)return value;
    if(value>SIZE_MAX-(alignment-remainder))return SIZE_MAX;
    return value+(alignment-remainder);
}
static int tasm_write_padding(int fd,size_t count) {
    static const uint8_t zeroes[64]={0};
    while(count){size_t n=count<sizeof zeroes?count:sizeof zeroes;if(!tasm_write_all(fd,zeroes,n))return 0;count-=n;}
    return 1;
}
static size_t tasm_string_add(char *table,size_t *used,const char *name) {
    size_t n=strlen(name)+1,offset=*used;
    if(n>SIZE_MAX-*used)return SIZE_MAX;
    memcpy(table+*used,name,n);*used+=n;return offset;
}
int tasm_write_elf64_object(const char *path,const tasm_result *result) {
    enum { S_NULL=0,S_TEXT=1,S_RELA_TEXT=2,S_SYMTAB=3,S_STRTAB=4,S_SHSTRTAB=5,S_COUNT=6 };
    static const char section_names[]="\0.text\0.rela.text\0.symtab\0.strtab\0.shstrtab\0";
    Elf64_Ehdr eh;Elf64_Shdr sh[S_COUNT];
    Elf64_Sym symbols[3+TASM_NLABEL+TASM_NFIX];
    Elf64_Rela relas[TASM_NFIX];
    char strtab[1+64*(TASM_NLABEL+TASM_NFIX+1)];
    size_t external_index[TASM_NFIX];
    size_t nlocal=0,nsym=0,nrela=0,str_used=1;
    size_t text_off=sizeof eh,rela_off,sym_off,str_off,shstr_off,shoff,cursor;
    size_t i,j;int fd,ok=0;
    if(!path||!result||!result->data||result->size==0||result->size>TASM_MAX||!result->object||result->object->symbol_count>TASM_NLABEL||result->object->relocation_count>TASM_NFIX||(result->object->symbol_count&&!result->object->symbols)||(result->object->relocation_count&&!result->object->relocations))return 0;
    memset(symbols,0,sizeof symbols);memset(relas,0,sizeof relas);strtab[0]=0;
    /* ELF symbol zero and the mandatory local .text section symbol. */
    nsym=2;
    symbols[1].st_info=ELF64_ST_INFO(STB_LOCAL,STT_SECTION);
    symbols[1].st_shndx=S_TEXT;
    for(i=0;i<result->object->symbol_count;i++){const tasm_object_symbol *sym=&result->object->symbols[i];if(!memchr(sym->name,'\0',sizeof sym->name)||sym->offset>result->size)return 0;if(!sym->global)nlocal++;}
    for(i=0;i<result->object->symbol_count;i++) {
        const tasm_object_symbol *sym=&result->object->symbols[i];
        if(!memchr(sym->name,'\0',sizeof sym->name)||sym->offset>result->size)return 0;
        if(!sym->global) {
            size_t idx=nsym++,nameoff=tasm_string_add(strtab,&str_used,sym->name);
            if(nameoff==SIZE_MAX)return 0;
            symbols[idx].st_name=(Elf64_Word)nameoff;
            symbols[idx].st_info=ELF64_ST_INFO(STB_LOCAL,STT_NOTYPE);
            symbols[idx].st_shndx=S_TEXT;
            symbols[idx].st_value=sym->offset;
        }
    }
    for(i=0;i<result->object->symbol_count;i++) {
        const tasm_object_symbol *sym=&result->object->symbols[i];
        if(sym->global) {
            size_t idx=nsym++,nameoff=tasm_string_add(strtab,&str_used,sym->name);
            if(nameoff==SIZE_MAX)return 0;
            symbols[idx].st_name=(Elf64_Word)nameoff;
            symbols[idx].st_info=ELF64_ST_INFO(STB_GLOBAL,STT_FUNC);
            symbols[idx].st_shndx=S_TEXT;
            symbols[idx].st_value=sym->offset;
        }
    }
    /* Preserve the original CLI contract: an object without an explicit
       _start label receives a synthetic global entry symbol at offset zero. */
    for(i=0;i<result->object->symbol_count;i++)if(!strcmp(result->object->symbols[i].name,"_start"))break;
    if(i==result->object->symbol_count) {
        size_t idx=nsym++,nameoff=tasm_string_add(strtab,&str_used,"_start");
        if(nameoff==SIZE_MAX)return 0;
        symbols[idx].st_name=(Elf64_Word)nameoff;
        symbols[idx].st_info=ELF64_ST_INFO(STB_GLOBAL,STT_FUNC);
        symbols[idx].st_shndx=S_TEXT;
        symbols[idx].st_value=0;
        symbols[idx].st_size=result->size;
    }
    for(i=0;i<result->object->relocation_count;i++) {
        const tasm_object_relocation *rel=&result->object->relocations[i];
        if(!memchr(rel->name,'\0',sizeof rel->name)||rel->offset>result->size||result->size-rel->offset<4)return 0;
        for(j=0;j<i;j++)if(!strcmp(result->object->relocations[j].name,rel->name))break;
        if(j<i)continue;
        {
            size_t idx=nsym++,nameoff=tasm_string_add(strtab,&str_used,rel->name);
            if(nameoff==SIZE_MAX||idx>=sizeof symbols/sizeof symbols[0])return 0;
            external_index[i]=idx;
            symbols[idx].st_name=(Elf64_Word)nameoff;
            symbols[idx].st_info=ELF64_ST_INFO(STB_GLOBAL,STT_NOTYPE);
            symbols[idx].st_shndx=SHN_UNDEF;
        }
    }
    for(i=0;i<result->object->relocation_count;i++) {
        const tasm_object_relocation *rel=&result->object->relocations[i];
        size_t symidx=0;
        for(j=0;j<result->object->relocation_count;j++) {
            if(!strcmp(result->object->relocations[j].name,rel->name)) {
                size_t k,seen=0;
                for(k=0;k<j;k++)if(!strcmp(result->object->relocations[k].name,rel->name))seen++;
                if(!seen){symidx=external_index[j];break;}
            }
        }
        relas[nrela].r_offset=rel->offset;
        relas[nrela].r_info=ELF64_R_INFO(symidx,R_X86_64_PC32);
        relas[nrela].r_addend=-4;
        nrela++;
    }
    rela_off=tasm_align_up(text_off+result->size,8);
    sym_off=tasm_align_up(rela_off+nrela*sizeof(Elf64_Rela),8);
    str_off=sym_off+nsym*sizeof(Elf64_Sym);
    shstr_off=str_off+str_used;
    shoff=tasm_align_up(shstr_off+sizeof section_names,8);
    if(rela_off==SIZE_MAX||sym_off==SIZE_MAX||shoff==SIZE_MAX||shoff>SIZE_MAX-sizeof sh)return 0;
    memset(&eh,0,sizeof eh);memcpy(eh.e_ident,ELFMAG,SELFMAG);
    eh.e_ident[EI_CLASS]=ELFCLASS64;eh.e_ident[EI_DATA]=ELFDATA2LSB;eh.e_ident[EI_VERSION]=EV_CURRENT;
    eh.e_type=ET_REL;eh.e_machine=EM_X86_64;eh.e_version=EV_CURRENT;eh.e_ehsize=sizeof eh;
    eh.e_shoff=shoff;eh.e_shentsize=sizeof(Elf64_Shdr);eh.e_shnum=S_COUNT;eh.e_shstrndx=S_SHSTRTAB;
    memset(sh,0,sizeof sh);
    sh[S_TEXT].sh_name=1;sh[S_TEXT].sh_type=SHT_PROGBITS;sh[S_TEXT].sh_flags=SHF_ALLOC|SHF_EXECINSTR;sh[S_TEXT].sh_offset=text_off;sh[S_TEXT].sh_size=result->size;sh[S_TEXT].sh_addralign=16;
    sh[S_RELA_TEXT].sh_name=7;sh[S_RELA_TEXT].sh_type=SHT_RELA;sh[S_RELA_TEXT].sh_offset=rela_off;sh[S_RELA_TEXT].sh_size=nrela*sizeof(Elf64_Rela);sh[S_RELA_TEXT].sh_link=S_SYMTAB;sh[S_RELA_TEXT].sh_info=S_TEXT;sh[S_RELA_TEXT].sh_addralign=8;sh[S_RELA_TEXT].sh_entsize=sizeof(Elf64_Rela);
    sh[S_SYMTAB].sh_name=18;sh[S_SYMTAB].sh_type=SHT_SYMTAB;sh[S_SYMTAB].sh_offset=sym_off;sh[S_SYMTAB].sh_size=nsym*sizeof(Elf64_Sym);sh[S_SYMTAB].sh_link=S_STRTAB;sh[S_SYMTAB].sh_info=2+nlocal;sh[S_SYMTAB].sh_addralign=8;sh[S_SYMTAB].sh_entsize=sizeof(Elf64_Sym);
    sh[S_STRTAB].sh_name=26;sh[S_STRTAB].sh_type=SHT_STRTAB;sh[S_STRTAB].sh_offset=str_off;sh[S_STRTAB].sh_size=str_used;sh[S_STRTAB].sh_addralign=1;
    sh[S_SHSTRTAB].sh_name=34;sh[S_SHSTRTAB].sh_type=SHT_STRTAB;sh[S_SHSTRTAB].sh_offset=shstr_off;sh[S_SHSTRTAB].sh_size=sizeof section_names;sh[S_SHSTRTAB].sh_addralign=1;
    fd=open(path,O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd<0)return 0;
    if(!tasm_write_all(fd,&eh,sizeof eh)||!tasm_write_all(fd,result->data,result->size))goto done;
    cursor=text_off+result->size;if(!tasm_write_padding(fd,rela_off-cursor))goto done;
    if(nrela&&!tasm_write_all(fd,relas,nrela*sizeof(Elf64_Rela)))goto done;
    cursor=rela_off+nrela*sizeof(Elf64_Rela);if(!tasm_write_padding(fd,sym_off-cursor))goto done;
    if(!tasm_write_all(fd,symbols,nsym*sizeof(Elf64_Sym))||!tasm_write_all(fd,strtab,str_used)||!tasm_write_all(fd,section_names,sizeof section_names))goto done;
    cursor=shstr_off+sizeof section_names;if(!tasm_write_padding(fd,shoff-cursor)||!tasm_write_all(fd,sh,sizeof sh))goto done;
    ok=1;
done:
    if(close(fd)!=0)ok=0;
    return ok;
}

#endif
#endif
