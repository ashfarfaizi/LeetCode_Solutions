# json-tokenizer

A small header-only C++17 tokenizer (lexer) for JSON text as defined by
RFC 8259. It turns a JSON document into a flat stream of tokens — the first
stage of a parser, a pretty-printer or a syntax highlighter.

## Features

- Punctuation tokens `{ } [ ] : ,` and the literals `true`, `false`, `null`
- Strings decoded with the standard escapes (`\" \\ \/ \b \f \n \r \t`);
  raw control characters are rejected
- `\uXXXX` escapes decoded to UTF-8, including surrogate pairs for
  characters outside the Basic Multilingual Plane
- Numbers validated against the JSON grammar (no leading zeros, no bare
  `.`, exponent must have digits) and returned exactly as written
- Every token records its byte offset and 1-based line and column; errors
  throw `jt::TokenizeError` with the same position, e.g.
  `invalid literal, expected 'null' at line 3, column 3`
- `jt::validate` / `jt::is_valid` (`json_validate.hpp`) check that the
  token stream forms exactly one JSON value, with an explicit stack (no
  recursion) and an optional maximum nesting depth
- `jt::minify` (`json_format.hpp`) strips insignificant whitespace from a
  valid document; `jt::escape_string` re-encodes a decoded string value as
  a JSON string literal
- `jt::pretty(src, indent)` re-indents a valid document with one element
  or member per line (default indent 2); empty `{}` / `[]` stay compact
- `jt::stats` (`json_stats.hpp`) counts objects, arrays, keys, strings,
  numbers, booleans and nulls and reports the maximum nesting depth
- `jt::flatten` (`json_paths.hpp`) lists every leaf value with its
  jq-style path (`.a.b[0]`, `.["odd key"]`), including empty `{}` / `[]`
- `jt::select(src, path)` (`json_paths.hpp`) returns the value at a path in
  the same syntax as `flatten` (`.a.b[0]`) as compact JSON, or
  `std::nullopt` when there is none
- `jt::keys(src, path)` (`json_paths.hpp`) lists the decoded member names
  of the object at a path in document order (repeats listed once), or
  `std::nullopt` when the value there is missing or not an object
- `jt::length(src, path)` (`json_paths.hpp`) counts the elements of the
  array, or the distinct members of the object, at a path (`std::nullopt`
  for a missing value or a scalar)
- `jt::elements(src, path)` (`json_paths.hpp`) returns each element of the
  array at a path as compact JSON, in order (`std::nullopt` when the value
  there is missing or not an array)
- `jt::type_of(src, path)` (`json_paths.hpp`) names the type of the value
  at a path the way jq's `type` does (`object`, `array`, `string`,
  `number`, `boolean`, `null`), or `std::nullopt` when there is none
- `jt::sort_keys(src)` (`json_format.hpp`) returns compact JSON with every
  object's members ordered by key (byte-wise, like `jq -S`), arrays
  untouched; pass the result to `jt::pretty` for indented canonical output
- `jt::find_duplicate_keys` (`json_lint.hpp`) reports every key repeated
  within one object, with its path and the positions of both occurrences
  (keys are compared after decoding escapes)
- `jt::strip_comments` (`json_comments.hpp`) blanks out `//` and `/* */`
  comments (JSONC) while keeping every byte's line and column, so the
  result can be fed to any of the functions above

## Build and test

```sh
make               # builds build/jtok and runs all tests
make test          # unit tests (build/tests) plus CLI smoke tests
```

or without make:

```sh
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Iinclude tests/tests.cpp -o build/tests && ./build/tests
g++ -std=c++17 -Wall -Wextra -Iinclude src/jtok.cpp -o build/jtok
```

## Command-line tool

`jtok` prints one token per line, or with `--check` only validates. It reads
a file argument or standard input and exits with 0 (valid), 1 (invalid JSON),
2 (usage / I/O error) or 3 (`--get` / `--keys` / `--length` / `--type` path not found). `--minify` prints the document on one line and
`--pretty[=N]` re-indents it (default 2 spaces); `--stats` prints a count
of each kind of value and the deepest nesting level; `--paths` prints one
`PATH = VALUE` line per leaf, handy for grepping or diffing configs;
`--get=PATH` prints just the value at one of those paths (a leaf or a whole
subtree) as compact JSON, exiting with status 3 when there is none;
`--keys=PATH` prints the member names of the object at that path, one JSON
string per line (exit status 3 when it is missing or not an object);
`--length=PATH` prints how many elements the array (or distinct members the
object) at that path has, exiting with status 3 for a missing value or a
scalar; `--type=PATH` prints the jq-style type name of the value there
(`object`, `array`, `string`, `number`, `boolean` or `null`), exiting with
status 3 when there is none. Only one
mode may be given. `--comments` accepts JSONC input such as editor config files; error
positions still refer to the original text. `--max-depth=N` rejects (exit
status 1) any document nested more than `N` arrays/objects deep, in every
mode, which is a cheap guard when feeding untrusted input to other tools.
`--strict` also rejects (exit status 1) objects that repeat a key, listing
every repeat; without it duplicates are accepted as RFC 8259 allows.
`--sort-keys` orders every object's members by key before printing, for
canonical output that diffs cleanly; it combines with `--minify`,
`--pretty` and `--get` (any other mode is a usage error):

```console
$ echo '{"port": 80, "host": {"name": "x", "ip": "1.2.3.4"}}' | ./build/jtok --sort-keys --minify
{"host":{"ip":"1.2.3.4","name":"x"},"port":80}
```

Examples of `--max-depth` and `--strict`:

```console
$ echo '[[[1]]]' | ./build/jtok --max-depth=2 --check
<stdin>:1:3: error: nesting deeper than 2 at line 1, column 3
$ echo '{"port": 80, "port": 8080}' | ./build/jtok --strict --check
<stdin>:1:14: error: duplicate key "port" at .port (first defined at line 1, column 2)
```

```console
$ echo '{"a": [1, true]}' | ./build/jtok
1:1 LBrace {
1:2 String "a"
1:5 Colon :
1:7 LBracket [
1:8 Number 1
1:9 Comma ,
1:11 True true
1:15 RBracket ]
1:16 RBrace }
$ echo '{"db": {"hosts": ["a", "b"]}}' | ./build/jtok --get=.db.hosts[1]
"b"
$ echo '{"name": "api", "db": {"host": "x", "port": 5432}}' | ./build/jtok --keys=.db
"host"
"port"
$ echo '{"db": {"hosts": ["a", "b", "c"]}}' | ./build/jtok --length=.db.hosts
3
$ echo '{"db": {"port": 5432}}' | ./build/jtok --type=.db.port
number
$ echo '[1,]' | ./build/jtok --check
<stdin>:1:4: error: expected a value but found ']' at line 1, column 4
$ echo '{"a": [1, {}]}' | ./build/jtok --pretty
{
  "a": [
    1,
    {}
  ]
}
```

## Usage

```cpp
#include "json_tokenizer.hpp"

jt::Tokenizer lexer(R"({"answer": 42})");
for (auto tok = lexer.next(); tok.type != jt::TokenType::End; tok = lexer.next())
    std::printf("%s %s\n", jt::type_name(tok.type), tok.value.c_str());
```
