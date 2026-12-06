#!/bin/sh
# Integration tests: run the ls binary against a generated directory tree and
# check its output. Usage: tests/integration.sh ./ls
set -eu

LS=${1:-./ls}
case "$LS" in
    /*) ;;
    *) LS="$(pwd)/$LS" ;;
esac

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

failures=0
fail() {
    echo "FAIL: $1"
    failures=$((failures + 1))
}
pass() {
    echo "ok:   $1"
}

# Names only, one per line, in the order ls printed them.
names() {
    "$LS" "$@" | tr -s ' \t' '\n' | sed '/^$/d'
}

expect_names() {
    desc=$1
    expected=$2
    shift 2
    actual=$(names "$@" | tr '\n' ' ' | sed 's/ $//')
    if [ "$actual" = "$expected" ]; then
        pass "$desc"
    else
        fail "$desc: expected '$expected', got '$actual'"
    fi
}

mkdir -p "$WORK/tree/sub"
printf 'b' > "$WORK/tree/b.txt"
printf 'a' > "$WORK/tree/a.txt"
printf 'C' > "$WORK/tree/C.txt"
printf 'h' > "$WORK/tree/.hidden"
printf 'x' > "$WORK/tree/sub/inner.txt"
head -c 2048 /dev/zero > "$WORK/tree/sub/two_k.bin"
chmod 644 "$WORK/tree/a.txt"
touch -t 202001010000 "$WORK/tree/a.txt"
touch -t 202101010000 "$WORK/tree/b.txt"
touch -t 202201010000 "$WORK/tree/C.txt"
touch -t 201901010000 "$WORK/tree/sub"

cd "$WORK"

expect_names "default sort is case-insensitive by name" "a.txt b.txt C.txt sub" tree
expect_names "-r reverses the order" "sub C.txt b.txt a.txt" -r tree
expect_names "-t sorts newest first" "C.txt b.txt a.txt sub" -t tree
expect_names "-tr sorts oldest first" "sub a.txt b.txt C.txt" -tr tree
expect_names "-a includes hidden entries" ". .. .hidden a.txt b.txt C.txt sub" -a tree

out=$("$LS" -l tree)
if echo "$out" | grep -q '^-rw-r--r-- .* a\.txt$'; then
    pass "-l prints mode string"
else
    fail "-l prints mode string: $out"
fi
if echo "$out" | grep -q '^d.* sub$'; then
    pass "-l marks directories with d"
else
    fail "-l marks directories with d: $out"
fi
if echo "$out" | head -n 1 | grep -q '^total [0-9][0-9]*$'; then
    pass "-l prints total line first"
else
    fail "-l prints total line first: $out"
fi

out=$("$LS" -lh tree/sub)
if echo "$out" | grep -q ' 2\.0K .* two_k\.bin$'; then
    pass "-lh prints human readable size"
else
    fail "-lh prints human readable size: $out"
fi

out=$("$LS" -R tree)
if echo "$out" | grep -q '^tree/sub:$' && echo "$out" | grep -q 'inner\.txt'; then
    pass "-R descends into subdirectories"
else
    fail "-R descends into subdirectories: $out"
fi

out=$("$LS" tree/a.txt)
if [ "$(echo "$out" | sed 's/ *$//')" = "tree/a.txt" ]; then
    pass "file argument prints the file"
else
    fail "file argument prints the file: '$out'"
fi

if "$LS" "$WORK/does-not-exist" > /dev/null 2>&1; then
    fail "missing path exits non-zero"
else
    pass "missing path exits non-zero"
fi

if [ "$failures" -ne 0 ]; then
    echo "$failures integration test(s) failed."
    exit 1
fi
echo "All integration tests passed."
