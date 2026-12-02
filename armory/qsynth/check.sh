#!/bin/sh
set -eu

work=$(mktemp -d build/qsynth/check.XXXXXX)
trap 'rm -f "$work"/*; rmdir "$work"' EXIT

runner=build/qsynth/s7-run
"$runner" qsynth/checks.scm

qsynth() {
    "$runner" qsynth/cli.scm "$@"
}

example=qsynth/examples
qsynth generate "$example/pricing.lang" > "$work/compiler.scm"
qsynth run "$work/compiler.scm" "$example/pricing.qs" "$example/static.scm" \
    "$example/inputs.scm" > "$work/vm.out"
test "$(cat "$work/vm.out")" = 173
qsynth bytecode "$work/compiler.scm" "$example/pricing.qs" "$example/static.scm" \
    > "$work/bytecode.scm"
grep -q '(halt)' "$work/bytecode.scm"

qsynth c "$work/compiler.scm" "$example/pricing.qs" "$example/static.scm" > "$work/pricing.c"
cat > "$work/driver.c" <<'EOF'
#include <stdio.h>
unsigned long qs_run(unsigned long count);
int main(void)
{
    printf("%lu\n", qs_run(12));
    return qs_run(9) != 68 || qs_run(10) != 145 || qs_run(65535) != 65527;
}
EOF
${CC:-cc} -std=c99 -pedantic -Wall -Wextra -Werror \
    "$work/pricing.c" "$work/driver.c" -o "$work/pricing"
"$work/pricing" > "$work/c.out"
cmp "$work/vm.out" "$work/c.out"

printf '%s\n' '((unit 7) (count 12))' > "$work/all-static.scm"
qsynth c "$work/compiler.scm" "$example/pricing.qs" "$work/all-static.scm" \
    > "$work/static.c"
grep -q 'qs_run(void)' "$work/static.c"
grep -q 'return 173UL;' "$work/static.c"

# A surface name need not survive a write/read round trip as quoted data.
printf '%s\n' '(language (primitive a\z +))' > "$work/escaped.lang"
printf '%s\n' '(program () (a\z 7 11))' > "$work/escaped.qs"
qsynth generate "$work/escaped.lang" > "$work/escaped-compiler.scm"
test "$(qsynth residual "$work/escaped-compiler.scm" "$work/escaped.qs")" = '(() 0 (lit 18))'

printf '%s\n' '(language) (language)' > "$work/extra.lang"
if qsynth generate "$work/extra.lang" > "$work/rejected.out" 2> "$work/error.out"; then
    echo "qsynth accepted trailing input" >&2
    exit 1
fi
test ! -s "$work/rejected.out"
grep -q 'expected exactly one datum' "$work/error.out"
echo "qsynth checks passed"
