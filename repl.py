
import traceback, argparse

def parse(text):
    words = []
    lines = text.splitlines()
    for line in lines:
        line = line.split("#", 1)[0]
        line_words = line.split()
        words.extend(line_words)
    return words

class FusType:
    pass

class Int(FusType):
    def __init__(self, idata=0):
        self.idata = idata
    def __str__(self):
        return "{}".format(self.idata)
    def __pos__(x):
        return Int(+x.idata)
    def __neg__(x):
        return Int(-x.idata)
    def __add__(x, y):
        return Int(x.idata + y.idata)
    def __sub__(x, y):
        return Int(x.idata - y.idata)
    def __mul__(x, y):
        return Int(x.idata * y.idata)
    def __div__(x, y):
        return Int(x.idata / y.idata)
    def __mod__(x, y):
        return Int(x.idata % y.idata)
    def __eq__(x, y):
        return Bool(x.idata == y.idata)
    def __ne__(x, y):
        return Bool(x.idata != y.idata)
    def __gt__(x, y):
        return Bool(x.idata > y.idata)
    def __lt__(x, y):
        return Bool(x.idata < y.idata)
    def __ge__(x, y):
        return Bool(x.idata >= y.idata)
    def __le__(x, y):
        return Bool(x.idata <= y.idata)

class Bool(FusType):
    def __init__(self, bdata=False):
        self.bdata = bdata
    def __str__(self):
        return "%true" if self.bdata else "%false"
    def __invert__(x):
        return Bool(not x.bdata)
    def __and__(x, y):
        return Bool(x.bdata and y.bdata)
    def __or__(x, y):
        return Bool(x.bdata or y.bdata)

class Str(FusType):
    def __init__(self, sdata=""):
        self.sdata = sdata
    def __str__(self):
        return "\"{}\"".format(self.sdata)
    def len(self):
        return Int(len(self.sdata))

class Arr(FusType):
    def __init__(self, adata=None):
        if adata is None:
            adata = []
        self.adata = adata
    def __str__(self):
        return " ".join(["'"] + ["{} ,".format(val) for val in self.adata])
    def __repr__(self):
        return "Arr({})".format(repr(self.adata))
    def len(self):
        return Int(len(self.adata))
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

class Obj(FusType):
    def __init__(self, odata=None, methods=None):
        if odata is None:
            odata = {}
        self.odata = odata
        self.methods = methods
    def __str__(self):
        parts = ["$"] + ["{} =.{}".format(val, key) for key, val in self.odata.items()]
        if self.methods:
            parts += [str(Obj(self.methods)), "=.%methods"]
        return " ".join(parts)
    def __repr__(self):
        return "Obj({})".format(repr(self.odata))
    def mkunique(self):
        self.odata = self.odata.copy()
    def set(self, key, val):
        self.odata[key] = val
    def get(self, key):
        return self.odata[key]

class Frame(FusType):
    def __init__(self, words=None, word_i=0, stack=None, vars=None):
        if words is None:
            words = []
        if stack is None:
            stack = []
        if vars is None:
            vars = {}
        self.words = words
        self.word_i = word_i
        self.stack = stack
        self.vars = vars
        self.fundef = None
        self.n_fundefs = 0
    def __str__(self):
        parts = ["["] + self.words[self.word_i:] + ["]"]
        if self.word_i > 0:
            parts += [str(self.word_i), "=.%pc"]
        if self.vars:
            parts += [str(Obj(self.vars)), "=.%vars"]
        if self.stack:
            parts += [str(Arr(self.stack)), "=.%stack"]
        return " ".join(parts)
    def __repr__(self):
        return "Frame({}, {}, {})".format(repr(self.words),
            repr(self.word_i), repr(self.stack), repr(self.vars))
    def push(self, val):
        self.stack.append(val)
    def pop(self):
        return self.stack.pop()
    def tos(self):
        return self.stack[-1]
    def pushword(self, word):
        self.words.append(word)
    def pushwords(self, words):
        self.words += words
    def getvar(self, word):
        val = self.vars[word]
        self.push(val)
    def setvar(self, word):
        val = self.pop()
        self.vars[word] = val
    def dup(self):
        val = self.tos()
        self.push(val)
    def drop(self):
        self.pop()
    def swap(self):
        x = self.pop()
        y = self.pop()
        self.push(x)
        self.push(y)
    def mkarr(self):
        self.push(Arr())
    def push_r(self):
        x = self.pop()
        a = self.tos()
        a.push_r(x)
    def push_l(self):
        x = self.pop()
        a = self.tos()
        a.push_r(x)
    def pop_r(self):
        a = self.tos()
        x = a.pop_r()
        self.push(x)
    def pop_l(self):
        a = self.tos()
        x = a.pop_l()
        self.push(x)
    def mkobj(self, **kwargs):
        self.push(Obj(**kwargs))
    def getobj(self, key):
        o = self.pop()
        val = o.get(key)
        self.push(val)
    def getmeth(self, key):
        x = self.pop()
        o = self.pop()
        meth = o.methods[key]
        meth2 = self.call(meth, o)
        val = self.call(meth2, x)
        self.push(val)
    def setobj(self, key):
        val = self.pop()
        o = self.tos()
        o.set(key, val)
    def pushfundef(self):
        if self.n_fundefs == 0:
            self.fundef = Frame()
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
    def call(self, f, x):
        frame = Frame(f.words, f.word_i, f.stack, f.vars)
        frame.push(x)
        action = frame.run()
        if action == "return":
            return frame.pop()
        if action == "wait":
            return frame
        if action == "fundef":
            raise Exception("Missing closing ']'?..")
        raise Exception("Unexpected return value: {}".format(action))

    def done(self):
        return (
            self.word_i == len(self.words)
            and not self.stack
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
            elif word == "[":
                self.pushfundef()
            elif word == "%true":
                self.push(Bool(True))
            elif word == "%false":
                self.push(Bool(False))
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
                self.push(a.len())
            elif word == "-":
                x = self.pop()
                self.push(-x)
            elif word == "++":
                x = self.pop()
                y = self.pop()
                self.push(x + y)
            elif word == "--":
                x = self.pop()
                y = self.pop()
                self.push(x - y)
            elif word == "//":
                x = self.pop()
                y = self.pop()
                self.push(x / y)
            elif word == "**":
                x = self.pop()
                y = self.pop()
                self.push(x * y)
            elif word == "%%":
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
                self.push(~x)
            elif word == "&&":
                x = self.pop()
                y = self.pop()
                self.push(x & y)
            elif word == "||":
                x = self.pop()
                y = self.pop()
                self.push(x | y)
            elif word == "@":
                x = self.pop()
                f = self.pop()
                val = self.call(f, x)
                self.push(val)
            elif word == "%wait":
                return "wait"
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
            elif word == ".%methods":
                o = self.pop()
                self.push(Obj(o.methods))
            elif word == "=.%methods":
                m = self.pop()
                o = self.tos()
                o.methods = m.odata
            elif word == ".%stack":
                f = self.pop()
                self.push(Arr(f.stack))
            elif word == ".%vars":
                f = self.pop()
                self.push(Obj(f.vars))
            elif word == ".%pc":
                f = self.pop()
                self.push(Int(f.word_i))
            elif word[0].isdigit():
                i = int(word)
                self.push(Int(i))
            elif word[0] == '"':
                self.push(Str(word[1:-1]))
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
        if self.fundef:
            return "fundef"
        return "return"

def test():
    words = parse("""

        "Basics" %p
        1 2 ++ 3 == %assert
        2 3 ** 6 == %assert
        %true %assert
        %false ! %assert
        "ok" %p

        "Fun" %p
        [ 1 ++ ] =f
        f 2 @ 3 == %assert
        [ %wait ++ ] =plus
        plus 1 @ 2 @ 3 == %assert
        "ok" %p

        "Fun-(nested)" %p
        [ [ ] %swap @ ] =f
        f 10 @ 10 == %assert
        [ %drop [ ] ] =f
        f 10 @ 20 @ 20 == %assert
        "ok" %p

        "Arr" %p
        ' 1 , 2 , 3 , =a
        a %len 3 == %assert
        a << 1 == %assert %len 2 == %assert
        a >> 3 == %assert %len 1 == %assert
        "ok" %p

        "Obj" %p
        $ 1 =.x 2 =.y =o
        o .x 1 == %assert
        o .y 2 == %assert
        "ok" %p

        "Obj-methods" %p
        $ 0 =.count $ [ %dup .count %wait ++ =.count ] =.add =.%methods =counter
        counter .count 0 == %assert
        counter 1 :add .count 1 == %assert
        counter 1 :add .count 2 == %assert
        counter %p
        "ok" %p

    """)
    frame = Frame(words)
    action = frame.run()
    assert action == "return"
    assert frame.done(), repr(frame)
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
