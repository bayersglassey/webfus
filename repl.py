
import traceback, argparse


def lex(text):
    words = []
    lines = text.splitlines()
    for line in lines:
        line = line.split("#", 1)[0]
        line_words = line.split()
        words.extend(line_words)
    return words

def bool_val(x):
    return 'true' if x else 'false'

def repr_val(x):
    if type(x) is list:
        return ' '.join(['('] + [repr_val(y) for y in x] + [')'])
    else:
        return str(x)

def obj_get(obj, get_key):
    obj_iter = iter(range(1, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if get_key == key:
            return obj[j]
    else:
        raise Exception("Couldn't find key {} in object {}".format(key, obj))

def obj_set(obj, set_key, set_val):
    obj_iter = iter(range(1, len(obj)))
    for i in obj_iter:
        key = obj[i]
        j = next(obj_iter)
        if set_key == key:
            return obj[:j] + [set_val] + obj[j+1:]
    else:
        return obj + [set_key, set_val]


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
            elif word.isdigit() or word[:1] == '-' and word[1:].isdigit:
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

    def load(self, code):
        self.code.extend(code)

    def run(self):
        while(self.code_i < len(self.code)):
            self.step()

    def get_action(self):
        action = self.code[self.code_i]
        self.code_i += 1
        return action

    def step(self):
        action = self.get_action()
        if type(action) is list:
            self.stack.append(action)
        elif type(action) is int:
            self.stack.append(action)
        elif action == 'true' or action == 'false' or action == 'null':
            self.stack.append(action)
        elif action == 'arr':
            self.stack.append(['arr'])
        elif action == 'obj':
            self.stack.append(['obj'])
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
            assert x[0] == 'arr'
            self.stack.append(str(len(x) - 1))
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
        elif action == '$':
            x = self.get_action()
            y = self.vars[x]
            self.stack.append(x)
        elif action == '=$':
            x = self.get_action()
            y = self.stack.pop()
            self.vars[x] = y
        elif action == '.':
            x = self.get_action()
            y = self.stack.pop()
            assert y[0] == 'obj'
            z = obj_get(y, x)
            self.stack.append(z)
        elif action == '=.':
            x = self.get_action()
            y = self.stack.pop()
            z = self.stack.pop()
            assert z[0] == 'obj'
            self.stack.append(obj_set(z, x, y))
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
            self.stack.append(x + y)
        elif action == '-':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(x - y)
        elif action == '*':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(x * y)
        elif action == '/':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(x / y)
        elif action == '%':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(x % y)
        elif action == '==':
            x = self.stack.pop()
            y = self.stack.pop()
            self.stack.append(bool_val(x == y))
        elif action == '!=':
            x = self.stack.pop()
            y = self.stack.pop()
            self.stack.append(bool_val(x != y))
        elif action == '<':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(bool_val(x < y))
        elif action == '>':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(bool_val(x > y))
        elif action == '<=':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(bool_val(x <= y))
        elif action == '>=':
            x = self.stack.pop()
            y = self.stack.pop()
            assert type(x) is int
            assert type(y) is int
            self.stack.append(bool_val(x >= y))
        elif action == 'not':
            x = self.stack.pop()
            assert x in {'true', 'false'}
            self.stack.append(bool_val(x != 'true'))
        elif action == 'and':
            x = self.stack.pop()
            y = self.stack.pop()
            assert x in {'true', 'false'}
            assert y in {'true', 'false'}
            self.stack.append(bool_val(x == 'true' and y == 'true'))
        elif action == 'or':
            x = self.stack.pop()
            y = self.stack.pop()
            assert x in {'true', 'false'}
            assert y in {'true', 'false'}
            self.stack.append(bool_val(x == 'true' or y == 'true'))
        elif action == 'p':
            x = self.stack.pop()
            print(repr_val(x))
        elif action == 'ps':
            print(' '.join(repr_val(x) for x in self.stack))
        elif action == 'pv':
            print(' '.join(
                "{} =$ {}".format(
                    repr_val(self.vars[x]), x)
                    for x in sorted(self.vars)))
        else:
            raise Exception("Unrecognized action: {}".format(action))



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
    print("No tests yet")

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Functious REPL')
    parser.add_argument('-T', '--test', action="store_true", default=False)
    args = parser.parse_args()

    if args.test:
        test()
    else:
        repl()

