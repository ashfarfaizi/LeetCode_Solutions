#!/bin/sh
# Smoke tests for the todo binary. Usage: sh tests/cli.sh path/to/todo
set -u
BIN=$1
DIR=$(mktemp -d)
trap 'rm -rf "$DIR"' EXIT
F="$DIR/t.txt"
fail=0

expect() {  # expect DESCRIPTION EXPECTED ACTUAL
    if [ "$2" != "$3" ]; then
        echo "cli: FAILED: $1"; echo "  expected: $2"; echo "  actual:   $3"
        fail=1
    fi
}

expect "add prints id" "added 1" "$("$BIN" -f "$F" add buy milk)"
"$BIN" -f "$F" add call mum >/dev/null
"$BIN" -f "$F" done 1
expect "list" "[x] 1  buy milk
[ ] 2  call mum" "$("$BIN" -f "$F" list)"
expect "TODO_FILE env" "[x] 1  buy milk
[ ] 2  call mum" "$(TODO_FILE="$F" "$BIN" list)"
"$BIN" -f "$F" done 9 2>/dev/null; expect "done missing id exits 1" 1 $?
"$BIN" -f "$F" done abc 2>/dev/null; expect "bad id is usage error" 2 $?
"$BIN" -f "$F" 2>/dev/null; expect "no command is usage error" 2 $?
"$BIN" -f "$F" edit 2 call dad
"$BIN" -f "$F" add water plants >/dev/null
"$BIN" -f "$F" rm 1
expect "edit and rm" "[ ] 2  call dad
[ ] 3  water plants" "$("$BIN" -f "$F" list)"
"$BIN" -f "$F" rm 1 2>/dev/null; expect "rm missing id exits 1" 1 $?
"$BIN" -f "$F" edit 2 2>/dev/null; expect "edit without text is usage error" 2 $?
"$BIN" -f "$F" add -p high pay rent >/dev/null
"$BIN" -f "$F" pri 3 low
expect "list sorted by priority" "[ ] 4  (high) pay rent
[ ] 2  call dad
[ ] 3  (low) water plants" "$("$BIN" -f "$F" list)"
"$BIN" -f "$F" pri 3 urgent 2>/dev/null; expect "bad level is usage error" 2 $?
"$BIN" -f "$F" done 2
expect "list --pending" "[ ] 4  (high) pay rent
[ ] 3  (low) water plants" "$("$BIN" -f "$F" list --pending)"
expect "list --done" "[ ] 2  call dad" "$("$BIN" -f "$F" list --done | tr x ' ')"
expect "clear" "cleared 1 task" "$("$BIN" -f "$F" clear)"
expect "clear again" "cleared 0 tasks" "$("$BIN" -f "$F" clear)"
expect "list after clear" "[ ] 4  (high) pay rent
[ ] 3  (low) water plants" "$("$BIN" -f "$F" list)"
"$BIN" -f "$F" done 3
"$BIN" -f "$F" undo 3
expect "undo reopens task" "[ ] 3  (low) water plants" "$("$BIN" -f "$F" list --pending | tail -n 1)"
"$BIN" -f "$F" undo 99 2>/dev/null; expect "undo missing id exits 1" 1 $?
expect "find is case-insensitive" "[ ] 4  (high) pay rent" "$("$BIN" -f "$F" find RENT)"
"$BIN" -f "$F" find nothing-here >/dev/null; expect "find with no match exits 1" 1 $?
"$BIN" -f "$F" find 2>/dev/null; expect "find without text is usage error" 2 $?
"$BIN" -f "$F" done 3
expect "stats" "2 tasks, 1 done (50%), 1 pending
pending: 1 high, 0 normal, 0 low" "$("$BIN" -f "$F" stats)"
expect "stats on empty list" "0 tasks, 0 done (0%), 0 pending" "$("$BIN" -f "$DIR/none.txt" stats)"
"$BIN" -f "$F" list --all 2>/dev/null; expect "unknown list flag is usage error" 2 $?

"$BIN" help | head -n 1 | grep -q '^usage: todo'; expect "help prints usage" 0 $?
"$BIN" --help >/dev/null; expect "--help exits 0" 0 $?
"$BIN" -h 2>/dev/null | grep -q 'todo help'; expect "-h lists help command" 0 $?
G="$DIR/multi.txt"
for t in a b c d; do "$BIN" -f "$G" add "$t" >/dev/null; done
"$BIN" -f "$G" done 1 3
expect "done with several ids" "[ ] 2  b
[ ] 4  d" "$("$BIN" -f "$G" list --pending)"
"$BIN" -f "$G" rm 2 9 2>/dev/null; expect "rm with unknown id exits 1" 1 $?
expect "rm with unknown id changes nothing" 4 "$("$BIN" -f "$G" list | wc -l | tr -d ' ')"
"$BIN" -f "$G" rm 2 4
expect "rm with several ids" "[x] 1  a
[x] 3  c" "$("$BIN" -f "$G" list)"
"$BIN" -f "$G" undo 1 x 2>/dev/null; expect "bad id among several is usage error" 2 $?

expect "next picks highest priority" "[ ] 4  (high) pay rent" "$("$BIN" -f "$F" next)"
"$BIN" -f "$G" next >/dev/null; expect "next with nothing pending exits 1" 1 $?
expect "next with nothing pending" "nothing to do" "$("$BIN" -f "$G" next)"

"$BIN" -f "$G" add -p high e >/dev/null
"$BIN" -f "$G" add -p high f >/dev/null
"$BIN" -f "$G" done 5
expect "list -p filters by priority" "[x] 5  (high) e
[ ] 6  (high) f" "$("$BIN" -f "$G" list -p high)"
expect "list -p combines with --pending" "[ ] 6  (high) f" "$("$BIN" -f "$G" list -p h --pending)"
expect "list --done -p normal" "[x] 1  a
[x] 3  c" "$("$BIN" -f "$G" list --done -p normal)"
"$BIN" -f "$G" list -p 2>/dev/null; expect "list -p without level is usage error" 2 $?
"$BIN" -f "$G" list --pending --done 2>/dev/null; expect "list with both filters is usage error" 2 $?

expect "export --md" "- [ ] **pay rent**
- [x] _water plants_" "$("$BIN" -f "$F" export --md)"
expect "export --csv" "id,done,priority,text
4,no,high,pay rent
3,yes,low,water plants" "$("$BIN" -f "$F" export --csv | tr -d '\r')"
"$BIN" -f "$F" export --xml 2>/dev/null; expect "export with unknown format is usage error" 2 $?
"$BIN" -f "$F" export 2>/dev/null; expect "export without format is usage error" 2 $?

A="$DIR/append.txt"
"$BIN" -f "$A" add -p high email Bob >/dev/null
"$BIN" -f "$A" append 1 about the invoice
expect "append extends text and keeps priority" "[ ] 1  (high) email Bob about the invoice" "$("$BIN" -f "$A" list)"
"$BIN" -f "$A" append 1 2>/dev/null; expect "append without text is usage error" 2 $?
"$BIN" -f "$A" append 7 more 2>/dev/null; expect "append to unknown id exits 1" 1 $?
"$BIN" -f "$A" prepend 1 re:
expect "prepend adds text at the start" "[ ] 1  (high) re: email Bob about the invoice" "$("$BIN" -f "$A" list)"
"$BIN" -f "$A" prepend 1 2>/dev/null; expect "prepend without text is usage error" 2 $?
"$BIN" -f "$A" prepend 7 more 2>/dev/null; expect "prepend to unknown id exits 1" 1 $?
expect "sub reports replacements" "replaced 1 occurrence" "$("$BIN" -f "$A" sub 1 Bob Alice)"
expect "sub rewrites the task" "[ ] 1  (high) re: email Alice about the invoice" "$("$BIN" -f "$A" list)"
"$BIN" -f "$A" sub 1 zzz y 2>/dev/null; expect "sub with no match exits 1" 1 $?
"$BIN" -f "$A" sub 7 a b 2>/dev/null; expect "sub on unknown id exits 1" 1 $?
"$BIN" -f "$A" sub 1 a 2>/dev/null; expect "sub without NEW is usage error" 2 $?

D="$DIR/doneall.txt"
"$BIN" -f "$D" add a >/dev/null
"$BIN" -f "$D" add b >/dev/null
"$BIN" -f "$D" done 1
expect "done --all reports how many changed" "completed 1 task" "$("$BIN" -f "$D" done --all)"
expect "done --all marks everything done" "[x] 1  a
[x] 2  b" "$("$BIN" -f "$D" list)"
expect "done --all with nothing pending" "completed 0 tasks" "$("$BIN" -f "$D" done --all)"
"$BIN" -f "$D" done --all 1 2>/dev/null; expect "done --all with ids is usage error" 2 $?

M="$DIR/match.txt"
"$BIN" -f "$M" add pay rent >/dev/null
"$BIN" -f "$M" add call mum >/dev/null
"$BIN" -f "$M" add Pay phone bill >/dev/null
expect "done --match reports how many changed" "completed 2 tasks" "$("$BIN" -f "$M" done --match pay)"
expect "done --match only finishes matching tasks" "[x] 1  pay rent
[ ] 2  call mum
[x] 3  Pay phone bill" "$("$BIN" -f "$M" list)"
expect "done --match joins words" "completed 1 task" "$("$BIN" -f "$M" done --match call mum)"
expect "done --match with no hits" "completed 0 tasks" "$("$BIN" -f "$M" done --match zzz)"
"$BIN" -f "$M" done --match 2>/dev/null; expect "done --match without text is usage error" 2 $?
expect "undo --match reopens done hits" "reopened 2 tasks" "$("$BIN" -f "$M" undo --match pay)"
expect "undo --match leaves other done tasks" "[ ] 1  pay rent
[x] 2  call mum
[ ] 3  Pay phone bill" "$("$BIN" -f "$M" list)"
expect "undo --match with no hits" "reopened 0 tasks" "$("$BIN" -f "$M" undo --match zzz)"
"$BIN" -f "$M" undo --match 2>/dev/null; expect "undo --match without text is usage error" 2 $?
expect "pri --match changes hits" "reprioritised 2 tasks" "$("$BIN" -f "$M" pri --match high pay)"
expect "pri --match reorders list" "[ ] 1  (high) pay rent
[ ] 3  (high) Pay phone bill
[x] 2  call mum" "$("$BIN" -f "$M" list)"
expect "pri --match skips tasks already at level" "reprioritised 0 tasks" "$("$BIN" -f "$M" pri --match h PAY)"
"$BIN" -f "$M" pri --match urgent pay 2>/dev/null; expect "pri --match bad level is usage error" 2 $?
"$BIN" -f "$M" pri --match high 2>/dev/null; expect "pri --match without text is usage error" 2 $?
"$BIN" -f "$M" pri --match normal pay >/dev/null
"$BIN" -f "$M" done --match pay >/dev/null
expect "rm --match removes done and pending hits" "removed 2 tasks" "$("$BIN" -f "$M" rm --match PAY)"
expect "rm --match keeps the rest" "[x] 2  call mum" "$("$BIN" -f "$M" list)"
expect "rm --match with no hits" "removed 0 tasks" "$("$BIN" -f "$M" rm --match zzz)"
"$BIN" -f "$M" rm --match 2>/dev/null; expect "rm --match without text is usage error" 2 $?

"$BIN" -f "$D" add c >/dev/null
expect "undo --all reports how many changed" "reopened 2 tasks" "$("$BIN" -f "$D" undo --all)"
expect "undo --all reopens every done task" "[ ] 1  a
[ ] 2  b
[ ] 3  c" "$("$BIN" -f "$D" list)"
expect "undo --all with nothing done" "reopened 0 tasks" "$("$BIN" -f "$D" undo --all)"
"$BIN" -f "$D" undo --all 2 2>/dev/null; expect "undo --all with ids is usage error" 2 $?

G="$DIR/findflags.txt"
"$BIN" -f "$G" add pay rent >/dev/null
"$BIN" -f "$G" add pay gas bill >/dev/null
"$BIN" -f "$G" done 1
expect "find --pending skips done tasks" "[ ] 2  pay gas bill" "$("$BIN" -f "$G" find --pending pay)"
expect "find --done skips pending tasks" "[x] 1  pay rent" "$("$BIN" -f "$G" find --done PAY)"
"$BIN" -f "$G" find --done gas >/dev/null; expect "find --done with no done match exits 1" 1 $?
"$BIN" -f "$G" find --pending 2>/dev/null; expect "find flag without text is usage error" 2 $?

U="$DIR/dup.txt"
"$BIN" -f "$U" add -p high water plants >/dev/null
"$BIN" -f "$U" done 1
expect "dup prints the new id" "added 2" "$("$BIN" -f "$U" dup 1)"
expect "dup copies text and priority as pending" "[x] 1  (high) water plants
[ ] 2  (high) water plants" "$("$BIN" -f "$U" list)"
"$BIN" -f "$U" dup 9 2>/dev/null; expect "dup unknown id exits 1" 1 $?
"$BIN" -f "$U" dup 2>/dev/null; expect "dup without id is usage error" 2 $?
"$BIN" -f "$U" dup 1 2 2>/dev/null; expect "dup with two ids is usage error" 2 $?

J="$DIR/json.txt"
expect "export --json of empty list" "[]" "$("$BIN" -f "$J" export --json)"
"$BIN" -f "$J" add buy milk >/dev/null
"$BIN" -f "$J" done 1
expect "export --json" '[
  {"id":1,"done":true,"priority":"normal","text":"buy milk"}
]' "$("$BIN" -f "$J" export --json)"
"$BIN" -f "$J" export --xml 2>/dev/null; expect "unknown export format is usage error" 2 $?

K="$DIR/count.txt"
expect "count of empty list" "0" "$("$BIN" -f "$K" count)"
"$BIN" -f "$K" add a >/dev/null
"$BIN" -f "$K" add b >/dev/null
"$BIN" -f "$K" add c >/dev/null
"$BIN" -f "$K" done 2
expect "count" "3" "$("$BIN" -f "$K" count)"
expect "count --pending" "2" "$("$BIN" -f "$K" count --pending)"
expect "count --done" "1" "$("$BIN" -f "$K" count --done)"
"$BIN" -f "$K" count --all 2>/dev/null; expect "count bad flag is usage error" 2 $?
"$BIN" -f "$K" count --done --pending 2>/dev/null; expect "count two flags is usage error" 2 $?

M="$DIR/import.txt"
expect "import --md" "imported 2 tasks" "$(printf -- '- [x] **ship it**\n- [ ] read \\*docs\\*\n' | "$BIN" -f "$M" import --md)"
expect "list after import" "[x] 1  (high) ship it
[ ] 2  read *docs*" "$("$BIN" -f "$M" list)"
expect "import of no items" "imported 0 tasks" "$(printf '# nothing\n' | "$BIN" -f "$M" import --md)"
"$BIN" -f "$M" import --csv </dev/null 2>/dev/null; expect "import unknown format is usage error" 2 $?
"$BIN" -f "$M" export --md | "$BIN" -f "$DIR/copy.txt" import --md >/dev/null
expect "export/import round trip" "$("$BIN" -f "$M" export --md)" "$("$BIN" -f "$DIR/copy.txt" export --md)"

[ $fail -eq 0 ] && echo "cli: all smoke tests passed"
exit $fail
