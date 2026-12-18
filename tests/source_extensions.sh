#!/usr/bin/env bash
# Run from the repository root after building flint.
set -eu

flint="$PWD/flint"
project=$(mktemp -d "${TMPDIR:-/tmp}/flint-sources.XXXXXX")
project=$(cd "$project" && pwd)
trap 'rm -r "$project"' EXIT
cd "$project"

# Keep each extension in its own directory to exercise directory discovery too.
mkdir src cpp extra asm preprocessed tests
cat >composition.json <<'JSON'
{
    "project_name": "mixed",
    "project_language": "c",
    "compiler_path": "cc",
    "entry_point": "src/main.c",
    "version": "1",
    "executable": true,
    "exclude_dirs": ["build"]
}
JSON
cat >src/main.c <<'C'
int answer(void);
int main(void) { return answer() != 42; }
C
# Link both assembly files into the executable and the test.
echo 'int sum(int a, int b) { return a + b; }' >extra/sum.cxx
cat >cpp/answer.cc <<'CPP'
extern const unsigned char left __asm__("flint_left");
extern const unsigned char right __asm__("flint_right");
int sum(int, int);
extern "C" int answer() { return sum(left, right); }
CPP
cat >asm/plain.s <<'ASM'
.data
.globl flint_left
flint_left: .byte 19
ASM
cat >preprocessed/expanded.S <<'ASM'
#define VALUE 23
.data
.globl flint_right
flint_right: .byte VALUE
ASM
cat >tests/test_answer.cc <<'CPP'
#include <stdio.h>
extern "C" int answer();
int main() {
    if (answer() != 42) return 1;
    puts("test_answer passed");
    return 0;
}
CPP

"$flint" gen
for source in cpp/answer.cc asm/plain.s preprocessed/expanded.S extra/sum.cxx; do
    grep -Fq "$source" compile_commands.json || { echo "Missing $source" >&2; exit 1; }
done
if grep -Fq 'test_answer.cc' compile_commands.json; then
    echo 'Test file included in the application' >&2
    exit 1
fi

"$flint" build
./build/mixed
"$flint" test >test.log
grep -Fx 'test_answer passed' test.log
