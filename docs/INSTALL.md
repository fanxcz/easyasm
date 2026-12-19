# Building and Installing EasyASM

## Platform support

The current assembler, ELF writer, and JIT helper target **Linux x86-64**. On Windows, use WSL2 with an x86-64 Ubuntu distribution. Native Windows and macOS binaries are not currently supported.

## Ubuntu / Debian

Install the build tools:

```sh
sudo apt update
sudo apt install -y build-essential make nasm git unzip
```

Clone the repository:

```sh
git clone https://github.com/fanxcz/easyasm.git
cd easyasm
```

Or download the source ZIP from:

https://github.com/fanxcz/easyasm/archive/refs/heads/main.zip

After extracting the ZIP, open a terminal in the extracted easyasm directory.

Build and test:

```sh
make clean all
make test
```

Run the hello-world example:

```sh
./tasm examples/hello_world.asm /tmp/easyasm-hello
/tmp/easyasm-hello
```

Run the benchmark:

```sh
make bench
```

## Windows 10/11 with WSL2

Open PowerShell as Administrator:

```powershell
wsl --install -d Ubuntu
```

Restart if Windows requests it. Launch Ubuntu from the Start menu and follow its first-run username setup. Then run the Ubuntu commands above.

To access a Windows download folder from WSL, use the mounted drive path, for example:

```sh
cd /mnt/c/Users/<your-user>/Downloads
unzip easyasm-main.zip
cd easyasm-main
make clean all
make test
```

Replace the example Windows username and ZIP filename with the actual values.

## What the build produces

- `tasm` — Linux x86-64 assembler command-line executable.
- `fnv1a-test`, `jit-test`, `invalid-operands-test` — test executables created by `make test`.

The generated assembly output is a Linux ELF executable, not a Windows EXE. Do not try to run it directly from Windows PowerShell or CMD.

## Test dependencies

- GCC or Clang and GNU Make are required to build.
- NASM is required by the byte-equivalence test.
- The example smoke tests and JIT test are run by `make test`.
- JIT tests execute generated machine code in the current process. Only test trusted source code.

## Troubleshooting

### `nasm required`

Install NASM:

```sh
sudo apt install nasm
```

### `make: command not found`

Install build tools:

```sh
sudo apt install build-essential make
```

### `Exec format error` in Windows

The generated output is Linux ELF. Run it inside WSL2 Ubuntu, not directly in Windows.

### Permission denied

The CLI creates executable output with executable permissions. If a filesystem mount blocks execution, move the generated file into the WSL Linux filesystem (for example `/tmp` or `~/`) and run it there.

## Current limitations

EasyASM is an early-development assembler, not a complete NASM replacement. Consult the feature matrix in the README and the language reference before relying on unlisted instructions or directives.
