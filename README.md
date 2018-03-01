# WEBFUS.

## What!

It's a little programming language.

Minimalist like C or LISP! Robuster than the former, but flatter than the latter.
I plan to write a game or two in it, and maybe some web apps.

Hello world etc:

```
mkproc(getline putline exit):
    vars: name
    'putline "Hello world." @ yield
    'getline "Name please: " @ yield arg ='name pause
    'putline "Hello, " 'name strconcat @ yield
    'exit 0 @ return
='hello
```

This repo contains simultaneous implementations in Python, C, and Javascript.
There is a common test suite (fus/tests.fus) to ensure that the implementations are mutually consistent.
The plan is to have them all be able to pass code and objects back and forth
(because [code](#code-and-program-state) is [data](doc/format.md)).

## How do I run it

### Python

New language features go into the Python implementation first (because it's just soooo easy).
So it should always pass the full test suite.

```
cd py
python repl.py -T  # run tests
python repl.py     # run the REPL

# Run an example file:
python repl.py -f ../fus/array.fus
```

### C

Under construction! Gets about halfway through the test suite.

```
cd c
./compile cli
./main -T  # run tests

# Parse an example file:
./main -f ../fus/array.fus -Tp

# Parse & run an example file:
./main -f ../fus/array.fus -r
```

### Javascript

The Javascript implementation just has a skeleton of the parser for now.

## What does it look like

It's stack-based and purely functional: all values are immutable.

The text of your code is lexed into words, which are either atomic or structured.

### Atomic values

Atomic values are names, strings, and integers:

```
asds a_name x2 + .x
"String!" "The usual \"escape characters\" are present.\nNew line."
1 -2 100  # Comments, by the way, start with "#" and are thrown away - they don't show up in the parsed data structure.
```

A note on the lexer: ".x" is actually 2 names, "." and "x". Names can consist of alphanumerics/underscore, or of symbols.
"(" and ")" are special: they're always lexed as individual names, so "(+)" is lexed the same as "( + )".

### Structured values

Structured values form arrays of other values:

```
(1 2 3)
(1 (2 3) ("four" "five"))
(lambda x (+ x 1))  # no, I'm just kidding, this isn't LISP. But this is a valid data structure.
```

By the way, the entire file always forms a big array. So each line in the previous example was one element of the 3-element array defined by that file.

### Code and program state

Now for code! Code is just an array interpreted as a series of instructions.
The instructions affect the state.
Webfus has the interesting property that it can represent its own state as a single value:

```
# The state is a structure:
(

    # The stack is a structure whose first element marks it as an array
    (arr 3)

    # The variable store is a structure whose first element marks it as an object
    (obj x "Hi!")

    # The code is a structure: an array of instructions
    ("Hi!" ='x 1 2 + 4 *)

    # The code index is an integer index into the code, representing the next instruction to be executed
    6

    # The callstack is an array which is used as a simple stack by control structures.
    # Elements are pushed to the callstack in pairs: code code_index
    ()

)
```

### Instructions

#### Literals


The most basic instructions are the literals: strings and integers cause their value to be pushed onto the stack.

There are also the usual arithmetic instructions, and "p" which pops a value from the stack and prints it to the console.

```
# Arithmetic:
1 2 + p  # prints 3
2 3 * p  # prints 6
6 3 / p  # prints 2

# Comparisons:
1 1 == p  # prints true

# Boolean logic:
true not p  # prints false

# Divide-by-zero error:
6 0 / p  # prints div_by_zero
6 0 /  div_by_zero == p  # prints true

# Note that true, false, and div_by_zero are just names.
# When interpreted as instructions, they push themselves to the stack (like integers and strings).

asd  # Runtime error: asd is a valid name, and can be used in data, but has no behaviour defined as an instruction.
```

#### Complex instructions

Structures are not allowed as literals. More generally, they are not valid instructions.

```
(1 2 3)  # This is a valid data structure, but you can't run it as code.
```

However, some instructions are expected to be followed by a structure. The simplest such instruction is "do", which should be followed by a block of code.

```
do (1 2 +) p  # prints 3
```

Slightly more complex instructions are "?" and "??", which can be pronounced "if/then" and "if/then/else" if you like:

```
true ? ("It was true!" p)  # prints "It was true!"
false ? ("It was true!" p)  # does nothing

true ?? ("A!" p) ("B!" p)  # prints "A!"
false ?? ("A!" p) ("B!" p)  # prints "B!"
```

### Arrays & objects

Webfus data is built out of names, strings, integers, and arrays; however, the code can't act on arrays directly.
Instead, arrays are used to encode other data structures, and there are instructions dedicated to modifying those structures.

```
# Valid array and object data (not code!):

# Array
(arr 1 2 3)

# Object
(obj x 1 y 2)
```

There are instructions for creating arrays and objects.

```
mkarr  # Push empty array onto stack: (arr)
1 ,    # The "," instruction pushes the topmost stack element (1) onto the next stack element (in this case, the empty array). Left on the stack is: (arr 1)
2 ,    # Etc: we can keep pushing values onto the array.

# So, the closest we can get to an array literal is something like this:
mkarr 1, 2, p  # prints (arr 1 2)

mkarr 1, 2, pop p  # "pop" pops the last element off the array, so this line prints 2
```

```
mkobj  # Push empty object onto stack: (obj)
1 =.x  # The "=." instruction is expected to be followed by a name. "=.x" could also be written "=. x". It adds the top stack element onto the object below it with the given attribute name: (obj x 1)
2 =.y  # Result: (obj x 1 y 2)
3 =.x  # Result: (obj x 3 y 2)

mkobj 1 =.x 2 =.y  .x p  # prints 1

mkobj 1 =.x 2 =.y  .z p  # prints does_not_have

mkobj .x does_not_have == p  # prints true

```

### Functions

to be continued...

