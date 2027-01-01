# bleep-lang
A tree-walk interpreter for Bleep's grammar. Works on Pratt Parsing and hand written Recursive Descent.

![Conway's Game of Life in Bleep](media/conway.gif)
## Compile on Linux
```
make
```

## Compile on windows
```
g++ -O3 src/*.cpp -o bleep.exe -Wextra -Wall
```

## Run a simple program
```go
func fib(n){
	if n <= 1{
		return n
	}
	return fib(n - 1) + fib(n - 2)
}

print fib(30) + "\n"
```
Note: This interpreter is slower than Python's interpreter so expect this to take about 3-5 seconds!

Checkout the example programs in `examples/` folder!
## Syntax
```go
# bindings (no semicolons)
var x = 10
const name = "bleep"
++x                              # prefix ++ / -- only

# homogeneous arrays
var nums = [1, 2, 3]
var empty_n = num[]              # empty arrays need a type
var empty_s = str[]
nums[0] = 42

# control flow (braces required, conditions must be boolean!)
if x == 11 {
  print "hi " + name + "\n"      # print is a statement not a function
} else {
  print "nope\n"
}

var i = 0
while i < len(nums) {
  ++i
  if i == 1 { continue }
  if i == 3 { break }
}

# Functions & recursion
func fib(n) {
  if n <= 1 { return n }
  return fib(n - 1) + fib(n - 2)
}

var line = input()               # builtins: len(), input(), chr(), ord(), to_num(), to_str() and sleep()
exit 0                           # exit statement (not necessary)
```
### Quirks
* **Dynamic Scoping**: Bindings/Functions are resolved up from the call-stack not lexically.
* **Mandatory Braces{}**: Braces are mandator for `if`, `else`, `while` and function declarations.
* **No else-if or elif**: Put `if` inside the `else{}` like C/C++ do!
* **Only prefix ++/--**: Bleep's grammar only has `++` and `--` in prefix.
* **Slow**: Because of the tree walk style the interpreter is extremely slow.

## File structure

| File | Description |
| :--- | :--- |
| `src/main.cpp` | the main file |
| `src/lexer.hpp` | core of the lexer |
| `src/parser.hpp` | core of the parser, builds statements and expressions; also executes them |
| `src/statement.hpp` | contains statements like function declaration and binding declaration |
| `src/expression.hpp` | deals with expressions like `a+b` |
| `src/environment.hpp` | deals with symbols |
| `src/token.hpp` | contains the token struct |
| `src/tokentype.hpp` | enum of availabe token types, like `PLUS`, `NUM` or `PRINT` |
| `src/sourceloc.hpp` | contains a struct which stores line and column number |
| `src/logger.hpp` | contains the error function |

## Resources used
The Lexer is based on JLOX (Crafting Interpreters); rest is just me duct taping random things to get this to work.

## Extra
Made in less than 7 days; purely for learning purposes. It's about 2k lines of C++ so you *can* read it but I don't recommend it.

## Todo
Fix certain function names
