
import traceback, argparse

def parse(text):
    words = []
    lines = text.splitlines()
    for line in lines:
        line = line.split("#", 1)[0]
        line_words = line.split()
        words.extend(line_words)
    return words

class Arr:
    def __init__(self, adata=None):
        if adata is None:
            adata = []
        self.adata = adata
    def __str__(self):
        return " ".join(["'"] + ["{} ,".format(val) for val in self.adata])
    def __repr__(self):
        return "Arr({})".format(repr(self.adata))
    def mkunique(self):
        self.adata = self.adata.copy()
    def push_r(self, val):
        self.adata.append(val)
    def push_l(self, val):
        self.insert(0, val)
    def pop_r(self):
        return self.adata.pop()
    def pop_l(self):
        return self.adata.pop(0)

class Obj:
    def __init__(self, odata=None, methods=None):
        if odata is None:
            odata = {}
        self.odata = odata
        self.methods = methods
    def __str__(self):
        if self.methods:
            parts = [str(Obj(self.methods)), "$$"]
        else:
            parts = ["$"]
        return " ".join(parts + ["{} =.{}".format(val, key) for key, val in self.odata.items()])
    def __repr__(self):
        return "Obj({})".format(repr(self.odata))
    def mkunique(self):
        self.odata = self.odata.copy()
    def set(self, key, val):
        self.odata[key] = val
    def get(self, key):
        return self.odata[key]

class Fun:
    def __init__(self, words=None, stack=None, vars=None):
        if words is None:
            words = []
        if stack is None:
            stack = []
        if vars is None:
            vars = {}
        self.words = words
        self.stack = stack
        self.vars = vars
    def __str__(self):
        parts = ["["] + self.words + ["]"]
        if self.vars:
            parts += [str(Obj(self.vars)), "=.%vars"]
        if self.stack:
            parts += [str(Arr(self.stack)), "=.%stack"]
        return " ".join(parts)
    def __repr__(self):
        return "Fun({})".format(repr(self.words, self.stack, self.vars))
    def pushword(self, word):
        self.words.append(word)

class Frame:
    def __init__(self, words=None):
        if words is None:
            words = []
        self.stack = []
        self.vars = {}
        self.fundef = None
        self.n_fundefs = 0
        self.words = words
        self.word_i = 0
    def __str__(self):
        return " ".join(
            ["["]
            + ["{}".format(val) for val in self.stack]
            + ["{} ={}".format(val, key) for key, val in self.vars.items()]
            + self.words
            + ["]"]
        )
    def push(self, val):
        self.stack.append(val)
    def pop(self):
        return self.stack.pop()
    def pushwords(self, words):
        self.words += words
    def getvar(self, word):
        val = self.vars[word]
        self.stack.append(val)
    def setvar(self, word):
        val = self.stack.pop()
        self.vars[word] = val
    def dup(self):
        val = self.stack[-1]
        self.stack.append(val)
    def drop(self):
        self.stack.pop()
    def swap(self):
        x = self.stack.pop()
        y = self.stack.pop()
        self.stack.append(x)
        self.stack.append(y)
    def mkarr(self):
        self.stack.append(Arr())
    def push_r(self):
        x = self.stack.pop()
        a = self.stack[-1]
        a.push_r(x)
    def push_l(self):
        x = self.stack.pop()
        a = self.stack[-1]
        a.push_r(x)
    def pop_r(self):
        a = self.stack[-1]
        x = a.pop_r()
        self.stack.append(x)
    def pop_l(self):
        a = self.stack[-1]
        x = a.pop_l()
        self.stack.append(x)
    def mkobj(self, **kwargs):
        self.stack.append(Obj(**kwargs))
    def getobj(self, key):
        o = self.pop()
        val = o.get(key)
        self.push(val)
    def getmeth(self, key):
        x = self.pop()
        o = self.pop()
        meth = o.methods[key]
        val = self.call(meth, [o, x])
        self.push(val)
    def setobj(self, key):
        val = self.pop()
        o = self.stack[-1]
        o.set(key, val)
    def pushfundef(self):
        if self.n_fundefs == 0:
            self.fundef = Fun()
        else:
            self.fundef.pushword("[")
        self.n_fundefs += 1
    def popfundef(self):
        self.n_fundefs -= 1
        if self.n_fundefs == 0:
            self.push(self.fundef)
            self.fundef = None
        else:
            self.fundef.pushword("]")
    def call(self, f, xs=None):
        frame = Frame(f.words)
        if xs is not None:
            for x in xs:
                frame.push(x)
        frame.run()
        return frame.pop()

    def done(self):
        return (
            self.word_i == len(self.words)
            and not self.fundef
        )

    def run(self):
        while self.word_i < len(self.words):
            word = self.words[self.word_i]
            self.word_i += 1

            if self.fundef:
                if word == "[":
                    self.pushfundef()
                elif word == "]":
                    self.popfundef()
                else:
                    self.fundef.pushword(word)
            elif word == "'":
                self.mkarr()
            elif word == "$":
                self.mkobj()
            elif word == "$$":
                x = self.pop()
                self.mkobj(methods=x.odata)
            elif word == "[":
                self.pushfundef()
            elif word == "%true":
                self.push(True)
            elif word == "%false":
                self.push(False)
            elif word == "%dup":
                self.dup()
            elif word == "%drop":
                self.drop()
            elif word == "%swap":
                self.swap()
            elif word == "<<":
                self.pop_l()
            elif word == ">>":
                self.pop_r()
            elif word == "=<<":
                self.push_l()
            elif word == "=>>" or word == ",":
                self.push_r()
            elif word == "%len":
                a = self.pop()
                self.push(len(a.adata))
            elif word == "+":
                x = self.pop()
                y = self.pop()
                self.push(x + y)
            elif word == "-":
                x = self.pop()
                y = self.pop()
                self.push(x - y)
            elif word == "/":
                x = self.pop()
                y = self.pop()
                self.push(x / y)
            elif word == "*":
                x = self.pop()
                y = self.pop()
                self.push(x * y)
            elif word == "%":
                x = self.pop()
                y = self.pop()
                self.push(x % y)
            elif word == "==":
                x = self.pop()
                y = self.pop()
                self.push(x == y)
            elif word == "<":
                x = self.pop()
                y = self.pop()
                self.push(x < y)
            elif word == ">":
                x = self.pop()
                y = self.pop()
                self.push(x > y)
            elif word == "<=":
                x = self.pop()
                y = self.pop()
                self.push(x <= y)
            elif word == ">=":
                x = self.pop()
                y = self.pop()
                self.push(x >= y)
            elif word == "!":
                x = self.pop()
                self.push(not x)
            elif word == "&&":
                x = self.pop()
                y = self.pop()
                self.push(x and y)
            elif word == "||":
                x = self.pop()
                y = self.pop()
                self.push(x or y)
            elif word == "@":
                x = self.pop()
                f = self.pop()
                val = self.call(f, [x])
                self.push(val)
            elif word == "%p":
                x = self.pop()
                print(x)
            elif word == "%pstack":
                print("\n".join("{}".format(val) for val in self.stack))
            elif word == "%pvars":
                print("\n".join(
                    "{} ={}".format(val, key) for key, val in self.vars.items()
                ))
            elif word == "%pall":
                print(self)
            elif word == "%exit":
                exit()
            elif word == "%assert":
                x = self.pop()
                assert x
            elif word[0].isdigit():
                i = int(word)
                self.push(i)
            elif word[0] == '"':
                self.push(word[1:-1])
            elif word[:2] == "=.":
                self.setobj(word[2:])
            elif word[0] == ".":
                self.getobj(word[1:])
            elif word[0] == ":":
                self.getmeth(word[1:])
            elif word[0] == "=":
                self.setvar(word[1:])
            elif word[0].isalpha():
                self.getvar(word)
            else:
                raise ValueError("Can't parse: {}".format(word))

def test():
    words = parse("""

        # Basics:
        1 2 + 3 == %assert
        2 3 * 6 == %assert
        %true %assert
        %false ! %assert

        # Fun:
        [ 1 + ] =f
        f 2 @ 3 == %assert

        # Fun (nested):
        [ [ ] %swap @ ] =f
        f 10 @ 10 == %assert
        [ %drop [ ] ] =f
        f 10 @ 20 @ 20 == %assert

        # Arr:
        ' 1 , 2 , 3 , =a
        a %len 3 == %assert
        a << 1 == %assert
        a >> 3 == %assert

        # Obj:
        $ 1 =.x 2 =.y =o
        o .x 1 == %assert
        o .y 2 == %assert

        # Obj methods:
        $ [ =x %dup .count x + =.count ] =.add $$ 0 =.count =counter
        counter .count 0 == %assert
        counter 1 :add .count 1 == %assert
        counter 1 :add .count 2 == %assert

    """)
    frame = Frame(words)
    frame.run()
    assert frame.done()
    print("Functious test OK.")

def repl():
    frame = Frame()
    while True:
        text = input(": " if frame.fundef else "> ")
        words = parse(text)
        frame.pushwords(words)
        try:
            frame.run()
        except Exception as e:
            traceback.print_exc()

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Functious REPL')
    parser.add_argument('-T', '--test', action="store_true", default=False)
    args = parser.parse_args()

    if args.test:
        test()
    else:
        repl()
