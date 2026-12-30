#!/bin/sh
# Smoke tests for the mgrep command line: exit codes and messages that the
# unit tests in tests.cpp cannot see. Usage: tests/cli.sh path/to/mgrep
set -u
MGREP=${1:-build/mgrep}
fail=0
pass=0

check() {  # check NAME EXPECTED ACTUAL
    if [ "$2" = "$3" ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        printf 'FAILED: %s\n  expected: %s\n  actual:   %s\n' "$1" "$2" "$3"
    fi
}

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
printf 'alpha\nbeta\n' > "$tmp/a.txt"

out=$("$MGREP" alpha "$tmp/a.txt"); check "match exit" "0" "$?"
check "match output" "alpha" "$out"
"$MGREP" gamma "$tmp/a.txt" > /dev/null; check "no match exit" "1" "$?"

err=$("$MGREP" alpha "$tmp/missing" 2>&1 > /dev/null); check "missing exit" "2" "$?"
check "missing message" "mgrep: $tmp/missing: cannot open file" "$err"

err=$("$MGREP" -s alpha "$tmp/missing" 2>&1 > /dev/null); check "-s exit" "2" "$?"
check "-s silences message" "" "$err"
out=$("$MGREP" -s alpha "$tmp/missing" "$tmp/a.txt" 2> /dev/null); check "-s other files" "2" "$?"
check "-s still scans other files" "$tmp/a.txt:alpha" "$out"

"$MGREP" -q -s alpha "$tmp/missing" "$tmp/a.txt"; check "-qs match wins" "0" "$?"
"$MGREP" -z alpha "$tmp/a.txt" 2> /dev/null; check "bad option" "2" "$?"

printf 'beta\r\ngamma\n' > "$tmp/pats"
out=$("$MGREP" -f "$tmp/pats" "$tmp/a.txt"); check "-f exit" "0" "$?"
check "-f reads patterns (CRLF ok)" "beta" "$out"
out=$("$MGREP" -f "$tmp/pats" -e alpha "$tmp/a.txt" | tr '\n' ' '); check "-f with -e" "alpha beta " "$out"
: > "$tmp/empty"
"$MGREP" -f "$tmp/empty" "$tmp/a.txt" > /dev/null; check "-f empty matches nothing" "1" "$?"
out=$("$MGREP" -v -f "$tmp/empty" "$tmp/a.txt" | wc -l | tr -d ' '); check "-vf empty selects all" "2" "$out"
"$MGREP" -f "$tmp/nope" "$tmp/a.txt" 2> /dev/null; check "-f missing file" "2" "$?"

mkdir -p "$tmp/d/sub" "$tmp/d/empty"
printf 'alpha one\n' > "$tmp/d/b.txt"
printf 'nothing\nalpha two\n' > "$tmp/d/sub/a.txt"
err=$("$MGREP" alpha "$tmp/d" 2>&1 > /dev/null); check "dir without -r exit" "2" "$?"
check "dir without -r message" "mgrep: $tmp/d: is a directory" "$err"
out=$("$MGREP" -rn alpha "$tmp/d" | tr '\n' '|'); check "-r exit" "0" "$?"
check "-r sorted with names" "$tmp/d/b.txt:1:alpha one|$tmp/d/sub/a.txt:2:alpha two|" "$out"
abs="$(cd "$(dirname "$MGREP")" && pwd)/$(basename "$MGREP")"
out=$(cd "$tmp/d/sub" && "$abs" -r alpha); check "-r defaults to ." "./a.txt:alpha two" "$out"
out=$("$MGREP" -rl two "$tmp/d"); check "-rl" "$tmp/d/sub/a.txt" "$out"
"$MGREP" -r alpha "$tmp/d/empty"; check "-r empty dir" "1" "$?"

printf 'alpha md\n' > "$tmp/d/notes.md"
out=$("$MGREP" -r --include='*.txt' alpha "$tmp/d" | tr '\n' '|'); check "--include" "$tmp/d/b.txt:alpha one|$tmp/d/sub/a.txt:alpha two|" "$out"
out=$("$MGREP" -r --exclude='*.txt' alpha "$tmp/d"); check "--exclude" "$tmp/d/notes.md:alpha md" "$out"
out=$("$MGREP" -rl --include='*.txt' --include='*.md' --exclude='a.*' alpha "$tmp/d" | tr '\n' '|'); check "--include/--exclude combine" "$tmp/d/b.txt|$tmp/d/notes.md|" "$out"
out=$("$MGREP" -r --include='?.txt' -c alpha "$tmp/d" | tr '\n' '|'); check "--include ?" "$tmp/d/b.txt:1|$tmp/d/sub/a.txt:1|" "$out"
out=$("$MGREP" --exclude='*.txt' alpha "$tmp/a.txt"); check "named files not filtered" "alpha" "$out"
"$MGREP" -r --include= alpha "$tmp/d" 2> /dev/null; check "--include= empty" "2" "$?"
mkdir -p "$tmp/d/.git" "$tmp/d/sub/build"
printf 'alpha git\n' > "$tmp/d/.git/config"
printf 'alpha obj\n' > "$tmp/d/sub/build/out.txt"
out=$("$MGREP" -rl alpha "$tmp/d" | wc -l | tr -d ' '); check "-r sees nested dirs" "5" "$out"
out=$("$MGREP" -rl --exclude-dir=.git --exclude-dir='b*d' alpha "$tmp/d" | tr '\n' '|'); check "--exclude-dir" "$tmp/d/b.txt|$tmp/d/notes.md|$tmp/d/sub/a.txt|" "$out"
err=$("$MGREP" -r --exclude-dir= alpha "$tmp/d" 2>&1 > /dev/null); check "--exclude-dir= empty" "2" "$?"
check "--exclude-dir= message" "mgrep: --exclude-dir needs a pattern" "$(echo "$err" | head -n 1)"
printf '# skip docs and nested copies\n\n*.md\r\na.*\n' > "$tmp/ignore"
out=$("$MGREP" -rl --exclude-dir=.git --exclude-dir=build --exclude-from="$tmp/ignore" alpha "$tmp/d"); check "--exclude-from" "$tmp/d/b.txt" "$out"
out=$("$MGREP" -rl --exclude-dir=.git --exclude-dir=build --exclude-from="$tmp/ignore" --include='*.md' alpha "$tmp/d"); check "--exclude-from beats --include" "" "$out"
err=$("$MGREP" -r --exclude-from="$tmp/nope" alpha "$tmp/d" 2>&1 > /dev/null); check "--exclude-from missing exit" "2" "$?"
check "--exclude-from missing message" "mgrep: $tmp/nope: cannot open exclude file" "$err"
"$MGREP" -r --exclude-from= alpha "$tmp/d" 2> /dev/null; check "--exclude-from= empty" "2" "$?"

out=$("$MGREP" --help 2> /dev/null | head -n 1); check "--help exit" "0" "$?"
check "--help on stdout" "usage: mgrep [-bicnovwxlLqrsHhTZ] [-m NUM] [-A NUM] [-B NUM] [-C NUM]" "$out"
err=$("$MGREP" --frobnicate x "$tmp/a.txt" 2>&1 > /dev/null); check "unknown long option exit" "2" "$?"
check "unknown long option message" "mgrep: unknown option --frobnicate" "$(echo "$err" | head -n 1)"

esc=$(printf '\033')
out=$("$MGREP" --color=always ph "$tmp/a.txt"); check "--color=always" "al${esc}[01;31mph${esc}[ma" "$out"
out=$("$MGREP" --colour=never ph "$tmp/a.txt"); check "--colour=never" "alpha" "$out"
out=$("$MGREP" --color ph "$tmp/a.txt"); check "--color auto off when piped" "alpha" "$out"
"$MGREP" --color=sometimes ph "$tmp/a.txt" 2> /dev/null; check "--color bad value" "2" "$?"
out=$(printf 'alpha\n' | "$MGREP" -H --label=log.txt alpha); check "--label prefix" "log.txt:alpha" "$out"
out=$(printf 'alpha\n' | "$MGREP" -l --label=log.txt alpha - "$tmp/a.txt" | tr '\n' '|'); check "--label with -l" "log.txt|$tmp/a.txt|" "$out"
out=$(printf 'alpha\n' | "$MGREP" -c alpha - "$tmp/a.txt" | head -n 1); check "default stdin name" "(standard input):1" "$out"
printf 'alpha\n' > "$tmp/b c.txt"
out=$("$MGREP" -lZ alpha "$tmp/a.txt" "$tmp/b c.txt" | od -An -c | tr -s ' \n' ' '); check "-lZ NUL-terminates names" "$(printf '%s\0%s\0' "$tmp/a.txt" "$tmp/b c.txt" | od -An -c | tr -s ' \n' ' ')" "$out"
out=$("$MGREP" -L --null gamma "$tmp/a.txt" | tr '\0' '|'); check "-L --null" "$tmp/a.txt|" "$out"
out=$("$MGREP" -Z alpha "$tmp/a.txt"); check "-Z without -l leaves lines alone" "alpha" "$out"
out=$("$MGREP" -- --help "$tmp/a.txt"); check "-- then --help is a pattern" "1" "$?"

printf 'Alpha one\nbeta\nALPHA two\n' > "$tmp/c.txt"
out=$("$MGREP" --ignore-case --line-number alpha "$tmp/c.txt" | tr '\n' '|'); check "--ignore-case --line-number" "1:Alpha one|3:ALPHA two|" "$out"
out=$("$MGREP" --count --invert-match alpha "$tmp/c.txt"); check "--count --invert-match" "3" "$out"
out=$("$MGREP" --files-with-matches beta "$tmp/a.txt" "$tmp/c.txt" | tr '\n' '|'); check "--files-with-matches" "$tmp/a.txt|$tmp/c.txt|" "$out"
out=$("$MGREP" --files-without-match one "$tmp/a.txt" "$tmp/c.txt"); check "--files-without-match" "$tmp/a.txt" "$out"
out=$("$MGREP" --only-matching --word-regexp --ignore-case alpha "$tmp/c.txt" | tr '\n' '|'); check "--only-matching --word-regexp" "Alpha|ALPHA|" "$out"
out=$("$MGREP" --line-regexp beta "$tmp/c.txt"); check "--line-regexp" "beta" "$out"
out=$("$MGREP" --with-filename beta "$tmp/a.txt"); check "--with-filename" "$tmp/a.txt:beta" "$out"
out=$("$MGREP" --no-filename beta "$tmp/a.txt" "$tmp/c.txt" | tr '\n' '|'); check "--no-filename" "beta|beta|" "$out"
out=$("$MGREP" --quiet beta "$tmp/a.txt"); check "--quiet exit" "0:" "$?:$out"
"$MGREP" --silent gamma "$tmp/a.txt"; check "--silent no match" "1" "$?"
err=$("$MGREP" --no-messages beta "$tmp/missing" 2>&1); check "--no-messages" "2:" "$?:$err"
out=$("$MGREP" --recursive --byte-offset --include=a.txt beta "$tmp"); check "--recursive --byte-offset" "$tmp/a.txt:6:beta" "$out"
"$MGREP" --ignore beta "$tmp/a.txt" 2> /dev/null; check "abbreviated long option rejected" "2" "$?"

printf 'a1\nb\nc\na2\nd\na3\n' > "$tmp/d.txt"
out=$("$MGREP" --max-count=2 a "$tmp/d.txt" | tr '\n' '|'); check "--max-count" "a1|a2|" "$out"
out=$("$MGREP" --after-context=1 a2 "$tmp/d.txt" | tr '\n' '|'); check "--after-context" "a2|d|" "$out"
out=$("$MGREP" --before-context=1 a2 "$tmp/d.txt" | tr '\n' '|'); check "--before-context" "c|a2|" "$out"
out=$("$MGREP" --context=1 c "$tmp/d.txt" | tr '\n' '|'); check "--context" "b|c|a2|" "$out"
out=$("$MGREP" --regexp=b --regexp=d "$tmp/d.txt" | tr '\n' '|'); check "--regexp repeated" "b|d|" "$out"
out=$("$MGREP" -c --regexp= "$tmp/d.txt"); check "--regexp= matches every line" "6" "$out"
printf 'a3\nc\n' > "$tmp/pats"
out=$("$MGREP" --file="$tmp/pats" "$tmp/d.txt" | tr '\n' '|'); check "--file" "c|a3|" "$out"
"$MGREP" --max-count=0 a "$tmp/d.txt" 2> /dev/null; check "--max-count=0 rejected" "2" "$?"
"$MGREP" --context=x a "$tmp/d.txt" 2> /dev/null; check "--context bad number" "2" "$?"
out=$("$MGREP" -A1 --group-separator='~~' -e a1 -e a3 "$tmp/d.txt" | tr '\n' '|'); check "--group-separator" "a1|b|~~|a3|" "$out"
out=$("$MGREP" -A1 --no-group-separator -e a1 -e a3 "$tmp/d.txt" | tr '\n' '|'); check "--no-group-separator" "a1|b|a3|" "$out"
out=$("$MGREP" -A1 --no-group-separator --group-separator= -e a1 -e a3 "$tmp/d.txt" | tr '\n' '|'); check "last separator option wins" "a1|b||a3|" "$out"
err=$("$MGREP" --max-count= a "$tmp/d.txt" 2>&1 > /dev/null | head -n 1); check "--max-count= needs a value" "mgrep: --max-count= needs a value" "$err"

out=$("$MGREP" -nT a2 "$tmp/d.txt"); check "-T after line number" "$(printf '4:\ta2')" "$out"
out=$("$MGREP" --initial-tab a2 "$tmp/d.txt"); check "--initial-tab without prefix" "a2" "$out"
out=$("$MGREP" -1 c "$tmp/d.txt" | tr '\n' '|'); check "-NUM context" "b|c|a2|" "$out"
out=$("$MGREP" -n1 c "$tmp/d.txt" | tr '\n' '|'); check "-n1 combined" "2-b|3:c|4-a2|" "$out"
out=$("$MGREP" -1n c "$tmp/d.txt" | tr '\n' '|'); check "-1n combined" "2-b|3:c|4-a2|" "$out"
out=$("$MGREP" -10 a3 "$tmp/d.txt" | wc -l | tr -d ' '); check "-NUM multi-digit" "6" "$out"
out=$("$MGREP" -1 -A0 a2 "$tmp/d.txt" | tr '\n' '|'); check "-NUM then -A overrides" "c|a2|" "$out"

echo "$pass/$((pass + fail)) cli checks passed"
[ "$fail" -eq 0 ]
