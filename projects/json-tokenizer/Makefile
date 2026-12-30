CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2

.PHONY: all test cli-test clean

all: build/jtok test

build/tests: tests/tests.cpp $(wildcard include/*.hpp)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -Iinclude tests/tests.cpp -o $@

build/jtok: src/jtok.cpp $(wildcard include/*.hpp)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -Iinclude src/jtok.cpp -o $@

test: build/tests cli-test
	./build/tests

# Smoke tests for the command-line tool.
cli-test: build/jtok
	@printf '{"a": [1, "x\\ny"]}' | ./build/jtok | diff - tests/cli_expected.txt
	@printf '[1, 2]' | ./build/jtok --check
	@! printf '[1,]' | ./build/jtok --check 2>/dev/null
	@printf '[1,]' | ./build/jtok --check 2>&1 | grep -q '^<stdin>:1:4: error:'
	@test "$$(printf '{ "a" : [ 1 , "x\\ty" ] }' | ./build/jtok --minify)" = '{"a":[1,"x\ty"]}'
	@printf '{"a":[1,{}]}' | ./build/jtok --pretty=4 | diff - tests/cli_pretty_expected.txt
	@! printf '[1 2]' | ./build/jtok --minify 2>/dev/null
	@printf '1' | ./build/jtok --check --minify 2>/dev/null; test $$? -eq 2
	@printf '1' | ./build/jtok --pretty=x 2>/dev/null; test $$? -eq 2
	@printf '{"a":[1,"s",true],"b":{}}' | ./build/jtok --stats | diff - tests/cli_stats_expected.txt
	@test "$$(printf '[1, // one\n 2 /* two */]' | ./build/jtok --comments --minify)" = '[1,2]'
	@! printf '[1 /* x */]' | ./build/jtok --check 2>/dev/null
	@printf '[1,\n /* open' | ./build/jtok --comments --check 2>&1 | grep -q '^<stdin>:2:2: error: unterminated block comment'
	@./build/jtok --help | head -1 | grep -q -- '--stats'
	@./build/jtok --help | head -1 | grep -q -- '--comments'
	@./build/jtok --help | head -1 | grep -q -- '--paths'
	@test "$$(printf '{"a":[1,{"b c":null}]}' | ./build/jtok --paths | tr '\n' '|')" = '.a[0] = 1|.a[1]["b c"] = null|'
	@! printf '{"a":}' | ./build/jtok --paths 2>/dev/null
	@printf '[[1]]' | ./build/jtok --max-depth=2 --check
	@printf '[[[1]]]' | ./build/jtok --max-depth=2 --minify 2>&1 | grep -q '^<stdin>:1:3: error: nesting deeper than 2'
	@! printf '[[[1]]]' | ./build/jtok --max-depth=2 --stats >/dev/null 2>&1
	@printf '1' | ./build/jtok --max-depth=0 2>/dev/null; test $$? -eq 2
	@./build/jtok --help | head -1 | grep -q -- '--max-depth'
	@printf '{"a":1,"b":{"a":2}}' | ./build/jtok --strict --check
	@! printf '{"a":1,"a":2}' | ./build/jtok --strict --check 2>/dev/null
	@printf '{"a":1,\n "a":2}' | ./build/jtok --strict --minify 2>&1 | grep -q '^<stdin>:2:2: error: duplicate key "a" at .a (first defined at line 1, column 2)'
	@test "$$(printf '{"a":1,"a":2}' | ./build/jtok --minify)" = '{"a":1,"a":2}'
	@./build/jtok --help | head -1 | grep -q -- '--strict'
	@test "$$(printf '{"a":{"b":[1, {"c" : 2}]}}' | ./build/jtok --get=.a.b[1])" = '{"c":2}'
	@test "$$(printf '{"my key":"v"}' | ./build/jtok --get='.["my key"]')" = '"v"'
	@printf '{"a":1}' | ./build/jtok --get=.b 2>/dev/null; test $$? -eq 3
	@printf '{"a":1}' | ./build/jtok --get=.b 2>&1 | grep -q '^<stdin>: no value at .b'
	@printf '{"a":}' | ./build/jtok --get=.a 2>/dev/null; test $$? -eq 1
	@printf '1' | ./build/jtok --get=a 2>/dev/null; test $$? -eq 2
	@printf '1' | ./build/jtok --get=. --stats 2>/dev/null; test $$? -eq 2
	@./build/jtok --help | head -1 | grep -q -- '--get=PATH'
	@test "$$(printf '{"b":1,"a":{"x y":2,"z":3},"b":4}' | ./build/jtok --keys=. | tr '\n' '|')" = '"b"|"a"|'
	@test "$$(printf '{"b":1,"a":{"x y":2,"z":3}}' | ./build/jtok --keys=.a | tr '\n' '|')" = '"x y"|"z"|'
	@test -z "$$(printf '{}' | ./build/jtok --keys=.)"
	@printf '{"a":[1]}' | ./build/jtok --keys=.a 2>/dev/null; test $$? -eq 3
	@printf '{"a":[1]}' | ./build/jtok --keys=.a 2>&1 | grep -q '^<stdin>: no object at .a'
	@printf '{}' | ./build/jtok --keys=x 2>/dev/null; test $$? -eq 2
	@printf '{}' | ./build/jtok --keys=. --get=. 2>/dev/null; test $$? -eq 2
	@./build/jtok --help | head -1 | grep -q -- '--keys=PATH'
	@test "$$(printf '{"a":[1,[2,3],{"x":1}],"b":{}}' | ./build/jtok --length=.a)" = 3
	@test "$$(printf '{"a":[1,[2,3],{"x":1}],"b":{}}' | ./build/jtok --length=.)" = 2
	@test "$$(printf '{"b":{}}' | ./build/jtok --length=.b)" = 0
	@printf '{"a":1}' | ./build/jtok --length=.a 2>/dev/null; test $$? -eq 3
	@printf '{"a":1}' | ./build/jtok --length=.a 2>&1 | grep -q '^<stdin>: no array or object at .a'
	@printf '[1,]' | ./build/jtok --length=. 2>/dev/null; test $$? -eq 1
	@printf '[]' | ./build/jtok --length=x 2>/dev/null; test $$? -eq 2
	@printf '[]' | ./build/jtok --length=. --keys=. 2>/dev/null; test $$? -eq 2
	@./build/jtok --help | head -1 | grep -q -- '--length=PATH'
	@test "$$(printf '{"a":[1,"s",{"b":null}],"t":false}' | ./build/jtok --type=.a)" = array
	@test "$$(printf '{"a":[1,"s",{"b":null}],"t":false}' | ./build/jtok --type=.a[1])" = string
	@test "$$(printf '{"a":[1,"s",{"b":null}],"t":false}' | ./build/jtok --type=.a[2].b)" = null
	@test "$$(printf '{"a":[-1.5e3],"t":false}' | ./build/jtok --type=.a[0])" = number
	@test "$$(printf '{"a":[1],"t":false}' | ./build/jtok --type=.t)" = boolean
	@test "$$(printf '{"a":1}' | ./build/jtok --type=.)" = object
	@printf '{"a":1}' | ./build/jtok --type=.b 2>/dev/null; test $$? -eq 3
	@printf '{"a":1}' | ./build/jtok --type=.b 2>&1 | grep -q '^<stdin>: no value at .b'
	@printf '{"a":}' | ./build/jtok --type=.a 2>/dev/null; test $$? -eq 1
	@printf '1' | ./build/jtok --type=a 2>/dev/null; test $$? -eq 2
	@printf '1' | ./build/jtok --type=. --length=. 2>/dev/null; test $$? -eq 2
	@./build/jtok --help | head -1 | grep -q -- '--type=PATH'
	@test "$$(printf '{"b":1,"a":{"d":[2,1],"c":0}}' | ./build/jtok --sort-keys --minify)" = '{"a":{"c":0,"d":[2,1]},"b":1}'
	@test "$$(printf '{"b":1,"a":2}' | ./build/jtok --sort-keys --pretty=1 | tr '\n' '|')" = '{| "a": 2,| "b": 1|}|'
	@test "$$(printf '{"x":{"z":1,"y":[{"q":1,"p":2}]}}' | ./build/jtok --get=.x --sort-keys)" = '{"y":[{"p":2,"q":1}],"z":1}'
	@printf '{"b":1,\n"a":}' | ./build/jtok --sort-keys --minify 2>&1 | grep -q '^<stdin>:2:5: error:'
	@printf '{}' | ./build/jtok --sort-keys 2>/dev/null; test $$? -eq 2
	@printf '{}' | ./build/jtok --sort-keys --check 2>/dev/null; test $$? -eq 2
	@./build/jtok --help | head -1 | grep -q -- '--sort-keys'
	@echo "cli tests passed"

clean:
	rm -rf build
