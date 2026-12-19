# Testing and Benchmarking

## Test layers

| Layer | Purpose | Current mechanism |
|---|---|---|
| Compile | Catch C17 and warning regressions | `make clean all` |
| FNV | Verify fixed mnemonic hash constants mathematically | `tests/fnv1a.c` |
| JIT | Exercise W^X allocation and a tiny return-value function | `tests/jit.c` |
| NASM parity | Compare emitted bytes against NASM | `tests/verify.sh` |
| ELF smoke | Run the generated Linux executable | `tests/verify.sh` |
| Benchmark | Measure assembler throughput | `make bench` |

## NASM parity requirements

The comparison suite should include every implemented instruction and operand shape. For memory addressing, include the ModR/M/SIB edge cases listed in [Encoding Notes](ENCODING.md). NASM is a test oracle only; it is not a runtime dependency of EasyASM.

## Benchmark interpretation

The benchmark warms up, runs a four-program source corpus for five measured samples using a monotonic clock, and reports each sample plus the median source MiB/s. It measures parser-plus-encoder throughput, not executable runtime performance, not generated-code speed, and not a comparison with NASM.

For meaningful results, record:
- compiler and version;
- CPU model and operating system;
- build flags;
- source corpus and total bytes;
- warm-up count and measured iterations;
- median and dispersion across multiple runs;
- both source MB/s and instructions/second;
- NASM timing only when measured with the same corpus and conditions.

Do not publish speedup claims without reproducible raw results.
