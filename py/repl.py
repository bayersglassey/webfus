
import traceback, argparse

from parser import Parser

DEBUG = False

class WaitForInput(Exception):
    # For State to report to REPL that it's waiting for more code
    pass

TYPES = {
    'arr': [],
    'obj': [],
    'bool': ['true', 'false'],
    'int': [],
    'str': [],
    'fun': [],
    'iter': ['done'],
    'nulltype': ['null'],
    'err': ['wrong_type', 'div_by_zero', 'does_not_have', 'out_of_bounds'],

    # 'type' should include all the other ones, but that's handled
    # automatically in val_type()
    'type': [],
}

def val_type(x):
    if type(x) is list:
        return x[0]
    elif type(x) is int:
        return 'int'
    elif type(x) is str:
        if x[0] == '"':
            return 'str'
        elif x in TYPES:
            return 'type'
        else:
            for t, vals in TYPES.items():
                for val in vals:
                    if x == val:
                        return t
    raise Exception("Type not found for: {}".format(x))


def bool_val(x):
    return 'true' if x else 'false'

def repr_val(x, flat=False):
    if type(x) is list:
        if flat:
            return '(...)' if x else '( )'
        else:
            return ' '.join(['('] + [repr_val(y) for y in x] + [')'])
    elif type(x) is str and x[0] == '"':
        return "\"{}\"".format(x[STR_HEADER:])
    else:
        return str(x)

STR_HEADER = 1
def mkstr(data=None):
    x = '"'
    if data is not None:
        x += data
    return x

ARR_HEADER = 1
def mkarr(data=None):
    x = ['arr']
    if data is not None:
        x.extend(data)
    return x

OBJ_HEADER = 1
def mkobj(data=None):
    x = ['obj']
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
        return 'does_not_have'

def obj_set(obj, set_key, set_val, start=OBJ_HEADER):
    obj_iter = iter(range(start, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if set_key == key:
            return obj[:j] + [set_val] + obj[j+1:]
    else:
        return 'does_not_have'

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

def get_next(it):
    t, stack, vars, code, code_i, callstack = it
    assert t == 'iter'
    x = stack[-1]
    new_it = ['proc', stack[:-1], vars, code, code_i, callstack]
    return new_it, x


class State:

    def __init__(self, is_repl=False):
        self.is_repl = is_repl

        self.stack = []
        self.vars = {}
        self.code = []
        self.code_i = 0
        self.callstack = []
        self.framestack = []

        self.push_frame()

    def load_code(self, code):
        self.code.extend(code)

    def push_code(self, code):
        self.callstack.append((self.code, self.code_i))
        self.code = code
        self.code_i = 0

    def pop_code(self):
        if self.callstack:
            self.code, self.code_i = self.callstack.pop()
        else:
            self.code_i = len(self.code)

    def clear_frame(self):
        self.stack = []
        self.vars = {}
        self.code = []
        self.code_i = 0
        self.callstack = []

    def push_frame(self):
        self.framestack.append((self.stack, self.vars, self.code,
            self.code_i, self.callstack))
        self.clear_frame()

    def pop_frame(self, ret):
        (self.stack, self.vars, self.code,
            self.code_i, self.callstack) = self.framestack.pop()
        self.stack.append(ret)

    def as_funlike(self, t='fun'):
        vars = []
        for key in self.vars:
            val = self.vars[key]
            vars.append(key)
            vars.append(val)
        return [
            t,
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
        self.stack = stack[ARR_HEADER:]
        vars_iter = iter(vars[OBJ_HEADER:])
        self.vars = {key: next(vars_iter) for key in vars_iter}
        self.code = code[:]
        self.code_i = code_i
        self.callstack = callstack[1:]

    def get_action(self, local=True):
        if not local:
            while self.code_i >= len(self.code):
                if self.callstack:
                    self.pop_code()
                elif self.is_repl and len(self.framestack) == 1:
                    raise WaitForInput()
                elif self.framestack:
                    x = self.stack.pop()
                    self.pop_frame(x)
                else:
                    return None
        action = self.code[self.code_i]
        self.code_i += 1
        return action

    def run(self):
        ok = True
        while ok:
            try:
                ok = self.step()
            except WaitForInput as e:
                return True
            except Exception as e:
                traceback.print_exc()
                def print_trace(code, code_i, depth=0):
                    tabs = "  " * depth
                    print("{}Caught at:   {}   <<-HERE   {}".format(
                        tabs,
                        ' '.join(
                            repr_val(x, flat=True)
                            for x in code[:code_i]),
                        ' '.join(
                            repr_val(x, flat=True)
                            for x in code[code_i:]),
                    ))
                print_trace(self.code, self.code_i)
                for i, frame in enumerate(self.framestack):
                    code = frame[2]
                    code_i = frame[3]
                    print_trace(code, code_i, i+1)
                return False
        return True

    def step(self):
        action = self.get_action(local=False)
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
            'wrong_type', 'div_by_zero', 'does_not_have',
            'out_of_bounds',
        }:
            self.stack.append(action)
        elif action == 'typeof':
            x = self.stack.pop()
            self.stack.append(val_type(x))
        elif action == 'mkarr':
            self.stack.append(mkarr())
        elif action == 'mkobj':
            x = self.get_action()
            assert type(x) is list
            vars = []
            for key in x:
                vars.append(key)
                vars.append('null')
            self.stack.append(mkobj(vars))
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
            assert type(x) is list
            assert x[0] == 'arr'
            self.stack.append(arr_len(x))
        elif action == 'concat':
            s2 = self.stack.pop()
            s1 = self.stack.pop()
            assert type(s1) is list
            assert s1[0] == 'arr'
            assert type(s1) is list
            assert s2[0] == 'arr'
            self.stack.append(mkarr(s1[ARR_HEADER:] + s2[ARR_HEADER:]))
        elif action == 'split':
            i = self.stack.pop()
            s = self.stack.pop()
            assert type(i) is int
            assert type(s) is list
            assert s[0] == 'arr'
            self.stack.append(mkarr(s[ARR_HEADER:ARR_HEADER+i:]))
            self.stack.append(mkarr(s[ARR_HEADER+i:]))
        elif action == 'slice':
            ilen = self.stack.pop()
            i0 = self.stack.pop()
            s = self.stack.pop()
            assert type(i0) is int
            assert type(ilen) is int
            i1 = i0 + ilen
            assert type(s) is list
            assert s[0] == 'arr'
            if i0 < 0 or i1 > len(s) - ARR_HEADER:
                self.stack.append('out_of_bounds')
            else:
                self.stack.append(mkarr(s[ARR_HEADER+i0:ARR_HEADER+i1]))
        elif action == 'indexof':
            s2 = self.stack.pop()
            s1 = self.stack.pop()
            assert type(s1) is list
            assert s1[0] == 'arr'
            try:
                i = s1[ARR_HEADER:].index(s2)
            except ValueError:
                i = 'null'
            self.stack.append(i)
        elif action == 'strlen':
            x = self.stack.pop()
            assert x[0] == '"'
            self.stack.append(len(x) - STR_HEADER)
        elif action == 'strconcat':
            s2 = self.stack.pop()
            s1 = self.stack.pop()
            assert s1[0] == '"'
            assert s2[0] == '"'
            self.stack.append(mkstr(s1[STR_HEADER:] + s2[STR_HEADER:]))
        elif action == 'strsplit':
            i = self.stack.pop()
            s = self.stack.pop()
            assert type(i) is int
            assert s[0] == '"'
            self.stack.append(mkstr(s[STR_HEADER:STR_HEADER+i]))
            self.stack.append(mkstr(s[STR_HEADER+i:]))
        elif action == 'strslice':
            ilen = self.stack.pop()
            i0 = self.stack.pop()
            s = self.stack.pop()
            assert type(i0) is int
            assert type(ilen) is int
            i1 = i0 + ilen
            assert s[0] == '"'
            if i0 < 0 or i1 > len(s) - STR_HEADER:
                self.stack.append('out_of_bounds')
            else:
                self.stack.append(mkstr(s[STR_HEADER+i0:STR_HEADER+i1]))
        elif action == 'strindexof':
            s2 = self.stack.pop()
            s1 = self.stack.pop()
            assert s1[0] == '"'
            assert s2[0] == '"'
            try:
                i = s1[STR_HEADER:].index(s2[STR_HEADER:])
            except ValueError:
                i = 'null'
            self.stack.append(i)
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
        elif action == 'vars':
            vars = self.get_action()
        elif action == 'rmvars':
            vars = self.get_action()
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
            if type(x) is not str or val_type(y) != 'obj':
                self.stack.append('wrong_type')
            else:
                z = obj_get(y, x)
                self.stack.append(z)
        elif action == '..':
            x = self.get_action()
            y = self.stack[-1]
            if type(x) is not str or val_type(y) != 'obj':
                self.stack[-1] = 'wrong_type'
                self.stack.append('wrong_type')
            else:
                z = obj_get(y, x)
                self.stack.append(z)
        elif action == '=.':
            x = self.get_action()
            y = self.stack.pop()
            z = self.stack.pop()
            if type(x) is not str or val_type(z) != 'obj':
                self.stack.append('wrong_type')
            else:
                self.stack.append(obj_set(z, x, y))
        elif action == '.@':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert val_type(y) == 'obj'
            z = obj_get(y, x)
            assert val_type(z) == 'fun'
            self.push_frame()
            self.load_funlike(z)
            self.stack.append(y)
        elif action == 'has':
            x = self.get_action()
            y = self.stack.pop()
            assert type(x) is str
            assert val_type(y) == 'obj'
            z = obj_has(y, x)
            self.stack.append(bool_val(z))
        elif action == 'keys':
            x = self.stack.pop()
            assert val_type(x) == 'obj'
            self.stack.append(obj_keys(x))
        elif action == 'vals':
            x = self.stack.pop()
            assert val_type(x) == 'obj'
            self.stack.append(obj_vals(x))
        elif action == 'attrs':
            x = self.stack.pop()
            assert val_type(x) == 'obj'
            self.stack.append(mkarr(x[OBJ_HEADER:]))
        elif action == '.$':
            x = self.stack.pop()
            y = self.stack.pop()
            if type(x) is not int or val_type(y) != 'arr':
                self.stack.append('wrong_type')
            else:
                z = arr_get(y, x)
                self.stack.append(z)
        elif action == '..$':
            x = self.stack.pop()
            y = self.stack[-1]
            if type(x) is not int or val_type(y) != 'arr':
                self.stack[-1] = 'wrong_type'
                self.stack.append('wrong_type')
            else:
                z = arr_get(y, x)
                self.stack.append(z)
        elif action == '=.$':
            x = self.stack.pop()
            y = self.stack.pop()
            z = self.stack.pop()
            if type(x) is not int or z[0] != 'arr':
                self.stack.append('wrong_type')
            else:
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
        elif action == 'scope':
            upvars = self.get_action()
            code = self.get_action()
            assert type(upvars) == list
            assert type(code) == list
            f = self.mkfunlike('proc', code, upvars)
            self.push_frame()
            self.load_funlike(f)
        elif action == 'mkfun':
            upvars = self.get_action()
            code = self.get_action()
            assert type(upvars) == list
            assert type(code) == list
            f = self.mkfunlike('fun', code, upvars)
            self.stack.append(f)
        elif action == 'mkproc':
            upvars = self.get_action()
            code = self.get_action()
            assert type(upvars) == list
            assert type(code) == list
            p = self.mkfunlike('proc', code, upvars)
            self.stack.append(p)
        elif action == '@':
            x = self.stack.pop()
            f = self.stack.pop()
            assert val_type(f) == 'fun'
            self.push_frame()
            self.load_funlike(f)
            self.stack.append(x)
        elif action == '@@':
            f = self.stack.pop()
            x = self.stack.pop()
            assert val_type(f) == 'fun'
            self.push_frame()
            self.load_funlike(f)
            self.stack.append(x)
        elif action == 'run':
            p = self.stack.pop()
            assert val_type(p) == 'proc'
            self.push_frame()
            self.load_funlike(p)
        elif action == 'arg':
            f = self.as_funlike()
            self.pop_frame(f)
        elif action == 'pause':
            f = self.as_funlike('proc')
            self.pop_frame(f)
        elif action == 'yield':
            it = self.as_funlike('iter')
            self.pop_frame(it)
        elif action == 'return':
            x = self.stack.pop()
            self.pop_frame(x)
        elif action == 'next':
            it = self.stack.pop()
            assert val_type(it) == 'iter'
            it, x = get_next(it)
            self.stack.append(it)
            self.stack.append(x)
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
            code = parse_file(x[STR_HEADER:])
            state = State()
            state.load_code(code)
            assert state.run()
            self.stack.append(state.stack[-1])
        else:
            raise Exception("Unrecognized action: {}".format(action))

        return True



def repl():
    parser = Parser()
    state = State(is_repl=True)
    while True:
        text = input("> " if parser.done() else ": ")
        parser.parse(text)
        if(parser.done()):
            code = parser.get()
            state.load_code(code)
            state.run()

            if not state.framestack:
                x = state.stack.pop()
                assert type(x) is list
                assert x[0] == 'arr'
                if x[1] == '"print':
                    print(repr_val(x[2]))

                    state.push_frame()

                elif x[1] == '"input':
                    f = x[3]
                    assert type(f) is list
                    assert val_type(f) == 'fun'
                    inpt = input(repr_val(x[2]))

                    state.push_frame()

                    state.push_frame()
                    state.load_funlike(f)
                    state.stack.append(mkstr(inpt))
                else:
                    raise Exception("UNKNOWN SYSCALL: {}".format(x[1]))

def parse_file(filename):
    with open(filename, 'r') as f:
        text = f.read()
    parser = Parser()
    parser.parse(text)
    return parser.get()

def run_file(filename):
    code = parse_file(filename)
    state = State()
    state.load_code(code)
    return state.run()

def test():
    run_file("../fus/tests.fus")

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Functious REPL')
    parser.add_argument('-T', '--test', action="store_true", default=False)
    parser.add_argument('-f', '--file', action="store", default=None)
    args = parser.parse_args()

    if args.test:
        test()
    elif args.file:
        run_file(args.file)
    else:
        repl()

