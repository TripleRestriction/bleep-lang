# bleep-lang
A tree-walk interpreter for Bleep's grammar. Works on Pratt Parsing and hand written Recursive Descent.

## Compile on Linux
```
make
```

## Compile on windows
```
g++ -O3 src/*.cpp -o bleep.exe -Wextra -Wall
```

## Run a simple program
```
func fib(n){
	if n <= 1{
		return n
	}
	return fib(n - 1) + fib(n - 2)
}

print fib(30) + "\n"
```
Note: This language is slower than Python so expect this to take about 3-5 seconds.

## TODO
Add some methods like input(), len()

Add break and continue statement for the while loop

Fix this readme

## Resources used
The Lexer is based on JLOX (Crafting Interpreters); rest is just me duct taping random things to get this to work.

## Extra
Made in less than 7 days; purely for learning purposes. It's about 2k lines of C++ so you *can* read it but I don't recommend it.