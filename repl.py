
import traceback, argparse

DEBUG = False

TYPES = {
    'arr': [],
    'obj': [],
    'bool': ['true', 'false'],
    'int': [],
    'str': [],
    'fun': [],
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


def lex(text):
    words = []
    lines = text.splitlines()
    for line in lines:
        line = line.split("#", 1)[0]
        while '"' in line:
            val = '"'
            left, right = line.split('"', 1)
            words.extend(left.split())
            while '\\' in right:
                left, right = right.split('\\', 1)
                val = val + left + right[:1]
                right = right[1:]
            left, right = right.split('"', 1)
            line = right[1:]
            val = val + left
            words.append(val)
        words.extend(line.split())
    return words

def bool_val(x):
    return 'true' if x else 'false'

def repr_val(x, flat=False):
    if type(x) is list:
        if flat:
            return '(...)'
        else:
            return ' '.join(['('] + [repr_val(y) for y in x] + [')'])
    elif type(x) is str and x[0] == '"':
        return "\"{}\"".format(x[1:])
    else:
        return str(x)

def obj_has(obj, has_key, start=2):
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if has_key == key:
            return True
    else:
        return False

def obj_get(obj, get_key, start=2):
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if get_key == key:
            return obj[j]
    else:
        raise Exception("Couldn't find key {} in object: {}".format(get_key, repr_val(obj)))

def obj_set(obj, set_key, set_val, start=2):
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if set_key == key:
            return obj[:j] + [set_val] + obj[j+1:]
    else:
        return obj + [set_key, set_val]

def arr_get(arr, i):
    assert i >= 0
    assert i < len(arr) - 1
    return arr[i+1]

def arr_set(arr, i, set_val):
    assert i >= 0
    assert i < len(arr) - 1
    return arr[:i+1] + [set_val] + arr[i+2:]


class Parser:

    def __init__(self):
        self.current = []
        self.stack = []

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

        words = lex(text)
        for word in words:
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

    def __init__(self):
        self.stack = []
        self.vars = {}
        self.code = []
        self.code_i = 0
        self.callstack = []
        self.framestack = []

    def load(self, code):
        self.code.extend(code)

    def push_code(self, code, code_i=0):
        self.callstack.append((self.code, self.code_i))
        self.code = code
        self.code_i = code_i

    def pop_code(self):
        self.code, self.code_i = self.callstack.pop()

    def run(self):
        ok = True
        while ok:
            ok = self.step()

    def get_action(self):
        while self.code_i >= len(self.code):
            if self.callstack:
                self.pop_code()
            elif self.framestack:
                x = self.stack.pop()
                self.pop_frame()
                self.stack.append(x)
            else:
                return None
        action = self.code[self.code_i]
        self.code_i += 1
        return action

    def as_fun(self):
        return [
            'fun',
            ['arr'] + self.stack,
            ['obj'] + [x for item in self.vars.items() for x in item],
            [] + self.code,
            self.code_i,
            ['arr'] + self.callstack,
        ]

    def load_fun(self, fun):
        t, stack, vars, code, code_i, callstack = fun
        assert t == 'fun'
        self.stack = stack[1:]
        vars_iter = iter(vars[1:])
        self.vars = {key: next(vars_iter) for key in vars_iter}
        self.code = code[:]
        self.code_i = code_i
        self.callstack = callstack[1:]

    def push_frame(self):
        self.framestack.append((self.stack, self.vars, self.code,
            self.code_i, self.callstack))

    def pop_frame(self):
        (self.stack, self.vars, self.code,
            self.code_i, self.callstack) = self.framestack.pop()

    def step(self):
        action = self.get_action()
        if action is None:
            return None

        if DEBUG:
            print()
            print("###", action, self.as_fun())
            print()

        if type(action) is list:
            self.stack.append(action)
        elif type(action) is int:
            self.stack.append(action)
        elif action[0] == '"':
            self.stack.append(action)
        elif action in {
            'true', 'false', 'null',
            'arr', 'obj', 'bool', 'int', 'str', 'fun',
            'nulltype', 'err', 'type',
            'div_by_zero', 'does_not_have', 'out_of_bounds',
        }:
            self.stack.append(action)
        elif action == 'typeof':
            x = self.stack.pop()
            self.stack.append(var_type(x))
        elif action == 'mkarr':
            self.stack.append(['arr'])
        elif action == 'mkobj':
            self.stack.append(['obj', []])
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
                self.stack.append(len(x) - 1)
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
            assert len(x) > 1
            self.stack.append(x[:-1])
            self.stack.append(x[-1])
        elif action == 'lpush':
            x = self.stack.pop()
            y = self.stack.pop()
            assert y[0] == 'arr'
            self.stack.append([x] + y)
        elif action == 'lpop':
            x = self.stack.pop()
            assert x[0] == 'arr'
            assert len(x) > 1
            self.stack.append(['arr'] + x[2:])
            self.stack.append(x[1])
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
        elif action == '::':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert y[0] == 'obj'
            z = obj_get(y[1], x, start=0)
            self.stack.append(z)
        elif action == '=::':
            x = self.get_action()
            y = self.stack.pop()
            z = self.stack.pop()
            assert type(x) is str
            assert z[0] == 'obj'
            self.stack.append(
                ['obj']
                + [obj_set(z[1], x, y, start=0)]
                + z[2:])
        elif action == ':':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert y[0] == 'obj'
            z = obj_get(y[1], x, start=0)
            self.push_frame()
            self.load_fun(z)
            self.stack.append(y)
        elif action == 'has':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert y[0] == 'obj'
            z = obj_has(y, x)
            self.stack.append(bool_val(z))
        elif action == 'methods':
            x = self.stack.pop()
            assert x[0] == 'obj'
            self.stack.append(['obj'] + x[1])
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
        elif action == 'pcs':
            print('\n'.join(
                "{} {}".format(code_i, repr_val(code))
                for code, code_i
                in self.callstack + [(self.code, self.code_i)]))
        elif action == 'mkfun':
            code = self.get_action()
            assert type(code) == list
            fun = ['fun', ['arr'], ['obj'], [] + code, 0, ['arr']]
            self.stack.append(fun)
        elif action == '@':
            x = self.stack.pop()
            f = self.stack.pop()
            self.push_frame()
            self.load_fun(f)
            self.stack.append(x)
        elif action == 'wait':
            f = self.as_fun()
            self.pop_frame()
            self.stack.append(f)
        elif action == 'assert':
            x = self.stack.pop()
            assert x in {'true', 'false'}
            if x != 'true':
                raise Exception("Failed assertion at:   {}   <<-HERE   {}".format(
                    ' '.join(
                        repr_val(x, flat=True)
                        for x in self.code[:self.code_i]),
                    ' '.join(
                        repr_val(x, flat=True)
                        for x in self.code[self.code_i:]),
                ))
        else:
            raise Exception("Unrecognized action: {}".format(action))

        return True



def repl():
    parser = Parser()
    frame = Frame()
    while True:
        text = input("> " if parser.done() else ": ")
        parser.parse(text)
        if(parser.done()):
            code = parser.get()
            frame.load(code)
            try:
                frame.run()
            except Exception as e:
                traceback.print_exc()

def test():

    # Parse tests
    parser = Parser()
    parser.parse("""
        "Basics" p
        1 2 + 3 == assert
        2 3 * 6 == assert
        true assert
        false not assert
        "ok" p

        "Fun" p
        mkfun ( 1 + ) =' f
        ' f 2 @ 3 == assert
        mkfun ( wait + ) =' plus
        ' plus 1 @ 2 @ 3 == assert
        "ok" p

        "Fun-(nested)" p
        mkfun ( mkfun ( ) swap @ ) =' f
        ' f 10 @ 10 == assert
        mkfun ( drop mkfun ( ) ) =' f
        ' f 10 @ 20 @ 20 == assert
        "ok" p

        "Arr" p
        mkarr 1 , 2 , 3 , =' a
        ' a 0 [] 1 == assert
        ' a 1 [] 2 == assert
        ' a
            20 1 =[]
            pop drop
            pop 20 == assert
        drop
        ' a len 3 == assert
        ' a lpop 1 == assert len 2 == assert
        ' a pop 3 == assert len 2 == assert
        "ok" p

        "Obj" p
        mkobj 1 =. x 2 =. y =' o
        ' o . x 1 == assert
        ' o . y 2 == assert
        "ok" p

        "Obj-methods" p
        mkobj
            0 =. count
            mkfun ( dup . count wait + =. count ) =:: add
        =' counter
        ' counter . count 0 == assert
        ' counter
            : add 1 @ dup . count 1 == assert
            : add 1 @ dup . count 2 == assert
        p
        "ok" p
    """)
    code = parser.get()

    # Run tests
    frame = Frame()
    frame.load(code)
    frame.run()

    print("Tests ok!")

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Functious REPL')
    parser.add_argument('-T', '--test', action="store_true", default=False)
    args = parser.parse_args()

    if args.test:
        test()
    else:
        repl()

