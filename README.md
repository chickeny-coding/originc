# OriginC

## Context

* [Features](#features)
* [Usages](#usages)
* [Syntax](#syntax)
  * [Global](#global)
  * [Function](#function)
  * [Value](#value)
  * [Variable](#variable)
  * [Block](#block)
  * [Identity](#identity)
* [Examples](#examples)
  * [0 Single Line and Multiple Lines](#0-single-line-and-multiple-lines)
    * [Code 0](#code-0)
    * [Output 0](#output-0)
  * [1 Nested Block](#1-nested-block)
    * [Code 1](#code-1)
    * [Output 1](#output-1)
  * [2 Calling Other Functions](#2-calling-other-functions)
    * [Code 2](#code-2)
    * [Output 2](#output-2)
  * [3 Calling Itself Recursively](#3-calling-itself-recursively)
    * [Code 3](#code-3)
    * [Output 3](#output-3)
  * [4 Variables and Conditional Operations](#4-variables-and-conditional-operations)
    * [Code 4](#code-4)
    * [Output 4](#output-4)
  * [5 And Gate by Currying](#5-and-gate-by-currying)
    * [Code 5](#code-5)
    * [Output 5](#output-5)

## Features

OriginC is a compiler which can compile `.og` file into executable.

If the source code is invalid, OriginC will print the error message to `stderr` and exit the compilation with code `1`.

## Usages

* Clone the repository from `GitHub` with `git`.

> Make sure you have `git`.

```sh
git clone git@github.com:chickeny-coding/OriginC.git
```

* Go into the repository.

```sh
cd OriginC/
```

* Write your own `.og` file.

> You had better to name it `src.og` because then you can just compile it with `Makefile`.

* Build the compiler.

> Make sure you have `make`.
>
> `Makefile` does 3 things: build OriginC, compile `src.og` into `dst.s` with `ogc`, and compile `dst.s` into `dst` with **Linux** `gcc`.
>
> You can remove all files built by `Makefile` with `make clean`.

```sh
make
```

* At last, run it.

```sh
./dst
```

## Syntax

### Global

A global is a whole program.

It must be several functions.

The function `_` will be the entry of the program.

Missing `_` function can occur linking error.

### Function

A function is a named block, which can call other functions or be called by other functions.

The definition of a function is the function name and the function block.

It must be a block with a pair of parentheses around.

A function **receives and only receives** 1 argument which is a value. The caller passes it by assigning `.!` to the argument.

A function returns 1 value, which can be a value or a function address. Returning a function address is for implementing currying. A function returns a value by assigning to `.!` or returns a function address by assigning to `` .` ``.

Every multiple arguments function must be converted into single argument functions by currying.

> Calling recursively is allowed.
>
> Endless recursion can occur Segmentation Fault.

### Value

A value can be `#F` or `#T`.

It is similar to `bool` in `C` (`C23+`).

### Variable

A variable is used with a `.` in front of it.

If many of the ancestor block nodes declared a variable with the same name, the most nested one will be chosen.

> The ancestor nodes of a node in a tree are all the nodes in the shortest path from that node to the tree root.

### Block

A block is several items in a pair of parentheses.

An item can be:

* An assignment, which is built with a `:`, a destination variable, and a value or a variable, assigns the destination variable to the value or variable. 2 special destination variables are available for assigning: `.!` and `` .` ``. `.!` is for arguments and return values and `` .` `` is for currying calling. More info in [Function](#function).
* Another block with a pair of parentheses around.
* A comment, which is a block with a pair of curly brackets around instead of a pair of parentheses and will be ignored in compilation.
* A function call, which is built with a `!` and the function name.
* A conditional operation, which is like `?:` operators in `C`, built with `?`, a value or a variable, and 2 block stands for then-block and else-block, and will choose the correct branch by the value at runtime.
* A declaration, which is built with a `$` and the variable name, declares the variable with value `0`.
* An identity, which will print the identity.

### Identity

An identity can be understood as a special string.

It is a string that doesn't include:

* `Whitespaces`, which means its `ASCII` code is not greater than `32`.
* `Address`, which is `` ` ``.
* `Assignment`, which is `:`.
* `BlockLeft`, which is `(`.
* `BlockRight`, which is `)`.
* `Call`, which is `!`.
* `CommentLeft`, which is `{`.
* `CommentRight`, which is `}`.
* `Conditional`, which is `?`.
* `Constant`, which is `#`.
* `Declaration`, which is `$`.
* `Variable`, which is `.`.

All identities **not** used as a variable name or a function name are printed in **pre-order** of the program AST separated with `\n`.

## Examples

### 0 Single Line and Multiple Lines

#### Code 0

```og
_
(
  print-in-single-line
  print in multiple lines
)
```

#### Output 0

```txt
print-in-single-line
print
in
multiple
lines
```

### 1 Nested Block

#### Code 1

```og
_
(
  (
    (
      (
        (
          (
            (
              (
                nested-here
                $ can-also-declare-something-here
              )
            )
          )
        )
      )
    )
  )
)
```

#### Output 1

```txt
nested-here
```

### 2 Calling Other Functions

#### Code 2

```og
f
(
  f
)
_
(
  before-calling
  ! f
  after-calling
)
```

#### Output 2

```txt
before-calling
f
after-calling
```

### 3 Calling Itself Recursively

#### Code 3

```og
_
(
  _
  ! _
)
```

#### Output 3

```txt
_
_
_
...
_
Segmentation fault         (core dumped) ./dst
```

### 4 Variables and Conditional Operations

#### Code 4

```og
_
(
  $x
  originc-is
  ? .x (bad) (super-good)
  and
  : .x #T
  ? .x (popular) (unpopular)
)
```

#### Output 4

```txt
originc-is
super-good
and
popular
```

### 5 And Gate by Currying

#### Code 5

```og
F
(
  : .! #F
)

\
(
)

&
(
  ? .!
  (
    : .` `\
  )
  (
    : .` `F
  )
)

_
(
  : .! #F
  ! &
  : .! #T
  ! .
  ? .!
  (
    T
  )
  (
    F
  )
  : .! #F
)
```

#### Output 5

```txt
F
```
