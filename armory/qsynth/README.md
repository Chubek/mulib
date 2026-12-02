# qsynth

The book's qsynth appendix implements a small language synthesizer and compiler
generator in s7 Scheme. A language definition supplies primitive aliases and
nonrecursive, eager derived forms. The generated compiler resolves a source
program into lexical slots and specializes it for known 16-bit word inputs.
It can emit a stack-machine program or a C99 function.

## Run the pricing example

From the book root, use a C compiler, Make, and an s7 source checkout containing
`s7.c` and `s7.h`. The build defaults to `S7/`; if it is absent, the version used
for this appendix can be obtained with:

```sh
git clone https://github.com/Conservatory/S7 S7
```

For another checkout, use `make -C qsynth S7=/path/to/s7`. The build was tested
with Conservatory s7 at `84c9c62`. No s7 headers or binaries are needed when
compiling the C emitted by qsynth.

```sh
make -C qsynth
q() { build/qsynth/s7-run qsynth/cli.scm "$@"; }
ex=qsynth/examples
out=build/qsynth

q generate "$ex/pricing.lang" > "$out/pricing-compiler.scm"
q run "$out/pricing-compiler.scm" "$ex/pricing.qs" \
  "$ex/static.scm" "$ex/inputs.scm"
# 173

q c "$out/pricing-compiler.scm" "$ex/pricing.qs" "$ex/static.scm" \
  > "$out/pricing.c"
cc -std=c99 -c "$out/pricing.c" -o "$out/pricing.o"
```

Use `residual` or `bytecode` in place of `c` to inspect the residual IR or
stack-machine instructions. Either output starts with the dynamic parameter
map and slot count. `run` takes a list of words in dynamic parameter order.
The static bindings file holds pairs of the form `(parameter word)`; use `-`
for no bindings. The generated C exports `unsigned long qs_run(...)`; link it
with a caller whose argument list matches the source parameter order after
removing the static parameters. Each argument must be in `0..65535`.

The CLI reads one datum per language, program, bindings, or arguments file.
It loads the generated compiler module as s7 source. The compiler module uses
`qsynth.scm`, and the CLI uses `backends.scm` for lowering and execution.

```sh
make -C qsynth check
```
