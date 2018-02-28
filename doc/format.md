
# Webfus data format

## Intro

The data format is very similar to LISP's s-expressions.
There are a handful of atomic data types, plus arrays.
Arrays are flat structures (not pairs as is the case with LISP lists).
Comments begin with "#" and go to the end of the line.

### Atomic Values

Atomic values are: names, integers, and strings.

#### Names

Names can begin with "_" or letters ("a" - "z", "A" - "Z").
The remaining characters can also be digits "0" - "9".

Examples of names:

    x
    y
    x2
    x_y
    _x

#### Integers

Integers have no maximum or minimum.
Non-decimal bases aren't implemented yet, but probably wouldn't use "0x..."-style notation.
Instead, a leading digit would indicate the base.

Examples of integers:

    23
    -1
    002
    1000

Examples of 1000 in various bases:

    # decimal
    1000

    # also decimal
    [a]1000

    # binary
    [1]1111101000

    # octal
    [7]1750

    # hex
    [f]3e8

### Composite Values

Composite values include arrays, objects, functions, iterators, and procedures.
However, only arrays can be directly represented in the text format.
The other types are equivalent to an array plus a "tag", which is itself an atomic value (a name).

#### Arrays

Arrays can be written using parentheses ("inline" style) or a colon ("indented" style).
Their tag is: arr

Examples of array in "inline" style:

    (1 2 (3 4) 5)

    (
        1 2
        (
            3
            4
        )
        5
    )

    (1
     2
       (3
        4)
     5)

    (    1
        2
    (  3
      4   )
     5    )

Examples of array in "indented" style:

    : 1 2 (3 4) 5

    : 1
        2 (3
            4)
                5

    :   1

        2

        : 3 4

        5

    :
        1
        2
        :
            3
            4
        5

Some notes on indentation:
Only the space character (" ") is allowed for indentation - tabs are a syntax error.
Empty lines (consisting only of spaces) are ignored.

#### Objects

Objects behave like arrays whose elements follow a specific pattern: (NAME VALUE NAME VALUE ...)
Their tag is: obj
Example: (&obj x 1 y 2)

#### "Funlikes" (functions, procedures, iterators)

Their tags are: fun proc iter
Example:

    : &fun

        # stack
        : 1 2 3

        # vars
        : x 1 y 2

        # code
        : 3 ps

        # code_i
        1

        # callstack
        :
            : 1 2 do (3 ps)
            3
            : 1 ='x 2 ='y do (1 2 do (3 ps))
            3

