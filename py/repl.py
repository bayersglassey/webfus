
import traceback, argparse

DEBUG = False

TYPES = {
    'arr': [],
    'obj': [],
    'bool': ['true', 'false'],
    'int': [],
    'str': [],
    'fun': [],
    'iter': ['done'],
    'nulltype': ['null'],
    'err': ['div_by_zero', 'does_not_have', 'out_of_bounds'],
    'type': [],
}

def var_type(x):
    if type(x) == list:
        return x[0]
    elif type(x) == int:
        return 'int'
    elif x[0] == '"':
        return 'str'
    elif x in TYPES:
        return 'type'
    else:
        for t, vals in TYPES.items():
            for val in vals:
                if x == val:
                    return t
    raise Exception("Type not found for: {}".format(x))


class Lexer:

    SPECIAL_CHARS = {'(', ')', ':'}

    def __init__(self):
        pass

    def eat(self):
        c = self.text[self.pos]
        self.pos += 1
        return c

    def get_indent(self):
        indent = 0
        while self.pos < len(self.text):
            c = self.text[self.pos]
            if c == ' ':
                indent += 1
            elif c == '\n':
                return self.indent
            elif c.isspace():
                raise Exception("Lex error: Indented with whitespace other than #32 (' '): #{}".format(ord(c)))
            else:
                break
            self.pos += 1
        self.indent = indent
        return indent

    def eat_whitespace(self):
        while self.pos < len(self.text):
            c = self.text[self.pos]
            if not c.isspace():
                return
            self.pos += 1

    def eat_comment(self):
        while self.pos < len(self.text):
            c = self.text[self.pos]
            if c == '\n':
                return
            self.pos += 1

    def get_sym(self):
        pos0 = self.pos
        while self.pos < len(self.text):
            c = self.text[self.pos]
            if c != '_' and not c.isalnum():
                break
            self.pos += 1
        return self.text[pos0:self.pos]

    def get_int(self):
        pos0 = self.pos
        while self.pos < len(self.text):
            c = self.text[self.pos]
            if not c.isdigit():
                break
            self.pos += 1
        return self.text[pos0:self.pos]

    def get_op(self):
        pos0 = self.pos
        while self.pos < len(self.text):
            c = self.text[self.pos]
            if (
                c in self.SPECIAL_CHARS or
                c.isspace() or
                c.isalnum() or
                c.isdigit()
            ):
                break
            self.pos += 1
        return self.text[pos0:self.pos]

    def get_str(self):
        # eat leading '"'
        self.pos += 1

        # we're building a string called "s"
        # first char is '"' to indicate that it's a string, not a symbol
        s = '"'

        while self.pos < len(self.text):
            c = self.text[self.pos]
            if c == '"':
                break
            elif c == '\\':
                self.pos += 1
                if self.pos >= len(self.text):
                    raise Exception("Lex error: Text ended with a backslash")
                c = self.text[self.pos]
                if c == 'n':
                    s += '\n'
                else:
                    s += c
            else:
                s += c
            self.pos += 1

        if self.pos < len(self.text):
            # eat trailing '"'
            self.pos += 1

        return s

    def get_word(self):
        # returns a string if a word was found.
        # otherwise returns None.
        # Special case: returns '\n' on newlines, even though '\n'
        # is not a valid word. Caller should do a special check for '\n'.
        while self.pos < len(self.text):
            c = self.text[self.pos]
            if c == '\n':
                self.eat()
                return '\n'
            elif c.isspace():
                self.eat_whitespace()
            elif c == ':':
                self.eat()
                self.indents.append(self.indent)
                return '('
            elif c in {'(', ')'}:
                return self.eat()
            elif c == '_' or c.isalpha():
                return self.get_sym()
            elif c.isdigit():
                return self.get_int()
            elif c == '#':
                self.eat_comment()
            elif c == '"':
                return self.get_str()
            else:
                return self.get_op()

    def lex(self, text):
        self.text = text
        self.pos = 0
        self.indent = 0
        self.indents = []

        self.get_indent()

        words = []
        while True:
            word = self.get_word()
            if not word:
                break
            elif word == '\n':
                new_indent = self.get_indent()
                while self.indents:
                    indent = self.indents[-1]
                    if new_indent <= indent:
                        self.indents.pop()
                        words.append(')')
                    else:
                        break
            else:
                words.append(word)

        return words


def bool_val(x):
    return 'true' if x else 'false'

def repr_val(x, flat=False):
    if type(x) is list:
        if flat:
            return '(...)' if x else '( )'
        else:
            return ' '.join(['('] + [repr_val(y) for y in x] + [')'])
    elif type(x) is str and x[0] == '"':
        return "\"{}\"".format(x[1:])
    else:
        return str(x)

ARR_HEADER = 1
def mkarr(data=None):
    x = ['arr']
    if data is not None:
        x.extend(data)
    return x

OBJ_HEADER = 2
OBJ_METHODS = 1
def mkobj(data=None, methods=None):
    if methods is None:
        methods = []
    x = ['obj', methods]
    if data is not None:
        x.extend(data)
    return x

def obj_keys(obj, start=OBJ_HEADER):
    keys = []
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        key = obj[i]
        keys.append(key)
        j = next(obj_iter)
    return mkarr(keys)

def obj_vals(obj, start=OBJ_HEADER):
    vals = []
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        j = next(obj_iter)
        val = obj[j]
        vals.append(val)
    return mkarr(vals)

def obj_methods(o):
    return mkobj(o[OBJ_METHODS])

def obj_has(obj, has_key, start=OBJ_HEADER):
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if has_key == key:
            return True
    else:
        return False

def obj_get(obj, get_key, start=OBJ_HEADER):
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if get_key == key:
            return obj[j]
    else:
        raise Exception("Couldn't find key {} in object: {}".format(get_key, repr_val(obj)))

def obj_set(obj, set_key, set_val, start=OBJ_HEADER):
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if set_key == key:
            return obj[:j] + [set_val] + obj[j+1:]
    else:
        return obj + [set_key, set_val]

def arr_len(arr):
    return len(arr) - ARR_HEADER

def arr_get(arr, i):
    assert i >= 0
    j = i + ARR_HEADER
    assert j < len(arr)
    return arr[j]

def arr_set(arr, i, set_val):
    assert i >= 0
    j = i + ARR_HEADER
    assert j < len(arr)
    return arr[:j] + [set_val] + arr[j+1:]


class Parser:

    def __init__(self, DEBUG=False):
        self.current = []
        self.stack = []
        self.DEBUG = DEBUG

    def done(self):
        return len(self.stack) == 0

    def get(self):
        assert self.done()
        previous = self.current
        self.current = []
        return previous

    def parse(self, text):
        current = self.current
        stack = self.stack

        lexer = Lexer()
        words = lexer.lex(text)
        for word in words:

            if self.DEBUG:
                tabs = "  " * len(self.stack)
                print("{}{}".format(tabs, word))

            if word == '(':
                stack.append(current)
                current = []
            elif word == ')':
                previous = current
                current = stack.pop()
                current.append(previous)
            elif word.isdigit() or word[:1] == '-' and word[1:].isdigit():
                current.append(int(word))
            else:
                current.append(word)

        self.current = current
        self.stack = stack


class Frame:

    def __init__(self, t='fun'):
        self.framestack = []

        self.clear_frame('root')
        self.push_frame()
        self.clear_frame(t)

    def clear_frame(self, t='fun'):
        self.t = t
        self.stack = []
        self.vars = {}
        self.clear_code()

    def load(self, code):
        self.code.extend(code)

    def clear_code(self):
        self.code = []
        self.code_i = 0
        self.callstack = []

    def push_code(self, code, code_i=0):
        self.callstack.append((self.code, self.code_i))
        self.code = code
        self.code_i = code_i

    def pop_code(self):
        if self.callstack:
            self.code, self.code_i = self.callstack.pop()
        else:
            self.code_i = len(self.code)

    def run(self):
        ok = True
        while ok:
            try:
                ok = self.step()
            except Exception as e:
                traceback.print_exc()
                print("Caught at:   {}   <<-HERE   {}".format(
                    ' '.join(
                        repr_val(x, flat=True)
                        for x in self.code[:self.code_i]),
                    ' '.join(
                        repr_val(x, flat=True)
                        for x in self.code[self.code_i:]),
                ))
                return False
        return True

    def do_ret(self):
        if self.t == 'root':
            raise Exception("Tried to pop the root frame")
        elif self.t == 'fun':
            x = self.stack.pop()
            self.pop_frame([x])
        elif self.t == 'proc':
            self.pop_frame([])
        elif self.t == 'iter':
            x = self.stack.pop()
            self.pop_frame(['done', x, bool_val(False)])
        else:
            raise Exception("Unrecognized value of self.t: {}".format(self.t))

    def get_action(self):
        while self.code_i >= len(self.code):
            if self.callstack:
                self.pop_code()
            elif self.framestack:
                self.do_ret()
            else:
                return None
        action = self.code[self.code_i]
        self.code_i += 1
        return action

    def as_funlike(self):
        vars = []
        for key in self.vars:
            val = self.vars[key]
            vars.append(key)
            vars.append(val)
        return [
            self.t,
            mkarr(self.stack),
            mkobj(vars),
            [] + self.code,
            self.code_i,
            mkarr(self.callstack),
        ]

    def mkfunlike(self, t, code, upvars):
        vars = []
        for key in upvars:
            val = self.vars[key]
            vars.append(key)
            vars.append(val)
        return [
            t,
            mkarr(),
            mkobj(vars),
            [] + code,
            0,
            mkarr(),
        ]

    def load_funlike(self, fun):
        t, stack, vars, code, code_i, callstack = fun
        self.t = t
        self.stack = stack[ARR_HEADER:]
        vars_iter = iter(vars[OBJ_HEADER:])
        self.vars = {key: next(vars_iter) for key in vars_iter}
        self.code = code[:]
        self.code_i = code_i
        self.callstack = callstack[1:]

    def push_frame(self):
        self.framestack.append((self.t, self.stack, self.vars, self.code,
            self.code_i, self.callstack))

    def pop_frame(self, rets):
        (self.t, self.stack, self.vars, self.code,
            self.code_i, self.callstack) = self.framestack.pop()
        self.stack += rets

    def step(self):
        action = self.get_action()
        if action is None:
            return None

        if DEBUG:
            print()
            print("###", action, self.as_funlike())
            print()

        if type(action) is list:
            self.stack.append(action)
        elif type(action) is int:
            self.stack.append(action)
        elif action[0] == '"':
            self.stack.append(action)
        elif action in {
            'true', 'false', 'null', 'done',
            'arr', 'obj', 'bool', 'int', 'str', 'fun',
            'nulltype', 'err', 'type',
            'div_by_zero', 'does_not_have', 'out_of_bounds',
        }:
            self.stack.append(action)
        elif action == 'typeof':
            x = self.stack.pop()
            self.stack.append(var_type(x))
        elif action == 'mkarr':
            self.stack.append(mkarr())
        elif action == 'mkobj':
            self.stack.append(mkobj())
        elif action == 'dup':
            self.stack.append(self.stack[-1])
        elif action == 'drop':
            self.stack.pop()
        elif action == 'swap':
            x = self.stack.pop()
            y = self.stack.pop()
            self.stack.append(x)
            self.stack.append(y)
        elif action == 'nip':
            x = self.stack.pop()
            y = self.stack.pop()
            self.stack.append(x)
        elif action == 'tuck':
            x = self.stack.pop()
            y = self.stack.pop()
            self.stack.append(x)
            self.stack.append(y)
            self.stack.append(x)
        elif action == 'over':
            x = self.stack.pop()
            y = self.stack.pop()
            self.stack.append(y)
            self.stack.append(x)
            self.stack.append(y)
        elif action == 'len':
            x = self.stack.pop()
            if type(x) is list:
                assert x[0] == 'arr'
                self.stack.append(arr_len(x))
            else:
                assert x[0] == '"'
                self.stack.append(len(x) - 1)
        elif action == 'push' or action == ',':
            x = self.stack.pop()
            y = self.stack.pop()
            assert y[0] == 'arr'
            self.stack.append(y + [x])
        elif action == 'pop':
            x = self.stack.pop()
            assert x[0] == 'arr'
            assert len(x) > ARR_HEADER
            self.stack.append(x[:-1])
            self.stack.append(x[-1])
        elif action == 'lpush':
            x = self.stack.pop()
            y = self.stack.pop()
            assert y[0] == 'arr'
            self.stack.append(mkarr([x] + y[ARR_HEADER:]))
        elif action == 'lpop':
            x = self.stack.pop()
            assert x[0] == 'arr'
            assert len(x) > ARR_HEADER
            self.stack.append(mkarr(x[ARR_HEADER+1:]))
            self.stack.append(x[ARR_HEADER])
        elif action == "'":
            x = self.get_action()
            y = self.vars[x]
            assert type(x) is str
            self.stack.append(y)
        elif action == "='":
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            self.vars[x] = y
        elif action == '.':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert y[0] == 'obj'
            z = obj_get(y, x)
            self.stack.append(z)
        elif action == '=.':
            x = self.get_action()
            y = self.stack.pop()
            z = self.stack.pop()
            assert type(x) is str
            assert z[0] == 'obj'
            self.stack.append(obj_set(z, x, y))
        elif action == '..@':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert y[0] == 'obj'
            z = obj_get(y[OBJ_METHODS], x, start=0)
            self.stack.append(z)
        elif action == '=..@':
            x = self.get_action()
            y = self.stack.pop()
            z = self.stack.pop()
            assert type(x) is str
            assert z[0] == 'obj'
            self.stack.append(
                mkobj(
                    z[OBJ_HEADER:],
                    obj_set(z[OBJ_METHODS], x, y, start=0)))
        elif action == '.@':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert y[0] == 'obj'
            z = obj_get(y[OBJ_METHODS], x, start=0)
            self.push_frame()
            self.load_funlike(z)
            self.stack.append(y)
        elif action == 'has':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert y[0] == 'obj'
            z = obj_has(y, x)
            self.stack.append(bool_val(z))
        elif action == 'keys':
            x = self.stack.pop()
            assert x[0] == 'obj'
            self.stack.append(obj_keys(x))
        elif action == 'vals':
            x = self.stack.pop()
            assert x[0] == 'obj'
            self.stack.append(obj_vals(x))
        elif action == 'attrs':
            x = self.stack.pop()
            assert x[0] == 'obj'
            self.stack.append(mkarr(x[OBJ_HEADER:]))
        elif action == 'methods':
            x = self.stack.pop()
            assert x[0] == 'obj'
            self.stack.append(obj_methods(x))
        elif action == '[]':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert y[0] == 'arr'
            z = arr_get(y, x)
            self.stack.append(z)
        elif action == '=[]':
            x = self.stack.pop()
            y = self.stack.pop()
            z = self.stack.pop()
            assert type(x) is int
            assert z[0] == 'arr'
            self.stack.append(arr_set(z, x, y))
        elif action == '++':
            x = self.stack.pop()
            assert type(x) is int
            self.stack.append(+x)
        elif action == '--':
            x = self.stack.pop()
            assert type(x) is int
            self.stack.append(-x)
        elif action == '+':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(y + x)
        elif action == '-':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(y - x)
        elif action == '*':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(y * x)
        elif action == '/':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            if x == 0:
                self.stack.append('div_by_zero')
            else:
                self.stack.append(y // x)
        elif action == '%':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            if x == 0:
                self.stack.append('div_by_zero')
            else:
                self.stack.append(y % x)
        elif action == '==':
            x = self.stack.pop()
            y = self.stack.pop()
            self.stack.append(bool_val(y == x))
        elif action == '!=':
            x = self.stack.pop()
            y = self.stack.pop()
            self.stack.append(bool_val(y != x))
        elif action == '<':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(bool_val(y < x))
        elif action == '>':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(bool_val(y > x))
        elif action == '<=':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(bool_val(y <= x))
        elif action == '>=':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(bool_val(y >= x))
        elif action == 'not':
            x = self.stack.pop()
            assert x in {'true', 'false'}
            self.stack.append(bool_val(x != 'true'))
        elif action == 'and':
            x = self.stack.pop()
            y = self.stack.pop()
            assert x in {'true', 'false'}
            assert y in {'true', 'false'}
            self.stack.append(bool_val(y == 'true' and x == 'true'))
        elif action == 'or':
            x = self.stack.pop()
            y = self.stack.pop()
            assert x in {'true', 'false'}
            assert y in {'true', 'false'}
            self.stack.append(bool_val(y == 'true' or x == 'true'))
        elif action == 'do':
            code = self.get_action()
            assert type(code) == list
            self.push_code(code)
        elif action == '?':
            code = self.get_action()
            x = self.stack.pop()
            assert type(code) == list
            assert x in {'true', 'false'}
            if x == 'true':
                self.push_code(code)
        elif action == '??':
            code1 = self.get_action()
            code2 = self.get_action()
            x = self.stack.pop()
            assert type(code1) == list
            assert type(code2) == list
            assert x in {'true', 'false'}
            if x == 'true':
                self.push_code(code1)
            else:
                self.push_code(code2)
        elif action == 'while':
            x = self.stack.pop()
            assert x in {'true', 'false'}
            if x != 'true':
                self.pop_code()
        elif action == 'break':
            n = self.get_action()
            assert type(n) == int
            for i in range(n):
                self.pop_code()
        elif action == 'continue':
            n = self.get_action()
            assert type(n) == int
            for i in range(n):
                self.pop_code()
            self.code_i = 0
        elif action == 'loop':
            self.code_i = 0
        elif action == 'p':
            x = self.stack.pop()
            print(repr_val(x))
        elif action == 'ps':
            print(' '.join(repr_val(x) for x in self.stack))
        elif action == 'pv':
            print(' '.join(
                "{} =' {}".format(
                    repr_val(self.vars[x]), x)
                    for x in sorted(self.vars)))
        elif action == 'pall':
            print("PALL: {}".format(self.as_funlike()))
        elif action == 'mkfun':
            upvars = self.get_action()
            code = self.get_action()
            assert type(upvars) == list
            assert type(code) == list
            fun = self.mkfunlike('fun', code, upvars)
            self.stack.append(fun)
        elif action == '@':
            x = self.stack.pop()
            f = self.stack.pop()
            assert f[0] == 'fun'
            self.push_frame()
            self.load_funlike(f)
            self.stack.append(x)
        elif action == 'wait':
            f = self.as_funlike()
            self.pop_frame([f])
        elif action == 'return':
            self.do_ret()
        elif action == 'mkiter':
            upvars = self.get_action()
            code = self.get_action()
            assert type(upvars) == list
            assert type(code) == list
            it = self.mkfunlike('iter', code, upvars)
            self.stack.append(it)
        elif action == 'yield':
            x = self.stack.pop()
            it = self.as_funlike()
            self.pop_frame([it, x, bool_val(True)])
        elif action == 'next':
            it = self.stack.pop()
            assert it[0] == 'iter'
            self.push_frame()
            self.load_funlike(it)
        elif action == 'raise':
            x = self.stack.pop()
            raise Exception("Raised: {}".format(repr_val(x)))
        elif action == 'assert':
            x = self.stack.pop()
            assert x in {'true', 'false'}
            if x != 'true':
                raise Exception("Failed assertion!")
        elif action == 'import':
            x = self.get_action()
            assert x[0] == '"'
            code = parse_file(x[1:])
            frame = Frame('fun')
            frame.load(code)
            assert frame.run()
            self.stack.append(frame.stack[-1])
        else:
            raise Exception("Unrecognized action: {}".format(action))

        return True



def repl(debug_lexer=False):
    parser = Parser()
    frame = Frame()
    while True:
        text = input("> " if parser.done() else ": ")
        lexer = Lexer()
        words = lexer.lex(text)

        if debug_lexer:
            print("LEXED: {}".format(words))
            continue

        parser.parse(text)
        if(parser.done()):
            code = parser.get()
            frame.load(code)
            frame.run()
            frame.clear_code()

def parse_file(filename):
    with open(filename, 'r') as f:
        text = f.read()
    parser = Parser()
    parser.parse(text)
    return parser.get()

def run_file(filename):
    code = parse_file(filename)
    frame = Frame()
    frame.load(code)
    return frame.run()

def test():
    run_file("../fus/tests.fus")

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Functious REPL')
    parser.add_argument('-T', '--test', action="store_true", default=False)
    parser.add_argument('-L', '--debug-lexer', action="store_true", default=False)
    parser.add_argument('-f', '--file', action="store", default=None)
    args = parser.parse_args()

    if args.test:
        test()
    elif args.file:
        run_file(args.file)
    elif args.debug_lexer:
        repl(debug_lexer=True)
    else:
        repl()

