#define _GNU_SOURCE
#define TASM_IMPLEMENTATION
#include "tinyasm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static char*readsrc(const char*p){FILE*f=fopen(p,"rb");long n;char*s;if(!f)return NULL;if(fseek(f,0,SEEK_END)||(n=ftell(f))<0||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}s=malloc((size_t)n+1);if(!s){fclose(f);return NULL;}if(fread(s,1,(size_t)n,f)!=(size_t)n){free(s);fclose(f);return NULL;}s[n]=0;fclose(f);return s;}
static double elapsed_seconds(struct timespec a, struct timespec b) {
    return (double)(b.tv_sec - a.tv_sec) +
           (double)(b.tv_nsec - a.tv_nsec) / 1000000000.0;
}
static int compare_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}
static int bench(void) {
    static const char *const corpus[] = {
        "mov rax,42\nmov rbx,1\nadd rax,rbx\nret\n",
        "mov rax,1\ncmp rax,2\njne done\nmov rax,0\ndone:\nret\n",
        "push r12\npop r12\nmov rax,99\nret\n",
        "mov rax,60\nmov rdi,0\nsyscall\n"
    };
    enum { SAMPLES = 5, ITERATIONS = 20000, WARMUP = 1000 };
    double rates[SAMPLES];
    size_t bytes = 0;
    unsigned i, j, sample;
    tasm_result result;
    for (i = 0; i < sizeof(corpus) / sizeof(corpus[0]); ++i)
        bytes += strlen(corpus[i]);
    for (i = 0; i < WARMUP; ++i) {
        if (!tasm_assemble(corpus[i % 4], &result)) {
            fprintf(stderr, "benchmark warm-up: %s\n", result.error);
            return 1;
        }
        tasm_result_free(&result);
    }
    for (sample = 0; sample < SAMPLES; ++sample) {
        struct timespec start, finish;
        if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
            perror("clock_gettime");
            return 1;
        }
        for (i = 0; i < ITERATIONS; ++i) {
            for (j = 0; j < sizeof(corpus) / sizeof(corpus[0]); ++j) {
                if (!tasm_assemble(corpus[j], &result)) {
                    fprintf(stderr, "benchmark: %s\n", result.error);
                    return 1;
                }
                tasm_result_free(&result);
            }
        }
        if (clock_gettime(CLOCK_MONOTONIC, &finish) != 0) {
            perror("clock_gettime");
            return 1;
        }
        {
            double seconds = elapsed_seconds(start, finish);
            double mib = (double)bytes * ITERATIONS / 1048576.0;
            rates[sample] = seconds > 0.0 ? mib / seconds : 0.0;
            printf("sample %u: %.2f MiB/s (%.3f s)\n",
                   sample + 1, rates[sample], seconds);
        }
    }
    qsort(rates, SAMPLES, sizeof(rates[0]), compare_double);
    printf("median: %.2f MiB/s | corpus: %zu bytes x %u iterations x %zu cases\n",
           rates[SAMPLES / 2], bytes, ITERATIONS,
           sizeof(corpus) / sizeof(corpus[0]));
    puts("Measures parser + encoder throughput, not generated-code execution speed.");
    return 0;
}
int main(int argc,char **argv) {
    char *source;
    const char *input_path;
    const char *output_path;
    int object_output=0;
    int ok;
    tasm_result result;

    if(argc==2&&!strcmp(argv[1],"--bench")) return bench();
    if(argc==4&&!strcmp(argv[1],"--object")) {
        object_output=1;
        input_path=argv[2];
        output_path=argv[3];
    } else if(argc==3) {
        input_path=argv[1];
        output_path=argv[2];
    } else {
        fprintf(stderr,
            "usage: tasm [--object] <input.asm> <output-file> | --bench\n");
        return 2;
    }

    source=readsrc(input_path);
    if(!source) { perror(input_path); return 1; }
    ok=object_output?tasm_assemble_object(source,&result):tasm_assemble(source,&result);
    free(source);
    if(!ok) {
        fprintf(stderr,"%u: %s\n",result.error_line,result.error);
        return 1;
    }

    ok=object_output
        ? tasm_write_elf64_object(output_path,&result)
        : tasm_write_elf64(output_path,&result);
    if(!ok) perror(output_path);
    tasm_result_free(&result);
    return ok?0:1;
}
