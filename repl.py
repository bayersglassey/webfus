
import traceback

class Arr:
    def __init__(self, data=None):
        if data is None:
            data = []
        self.data = data
    def __str__(self):
        return " ".join(["'"] + ["{} ,".format(val) for val in self.data])
    def __repr__(self):
        return "Arr({})".format(repr(self.data))
    def mkunique(self):
        self.data = self.data.copy()
    def push_r(self, val):
        self.data.append(val)
    def push_l(self, val):
        self.insert(0, val)
    def pop_r(self):
        return self.data.pop()
    def pop_l(self):
        return self.data.pop(0)

class Obj:
    def __init__(self, data=None, methods=None):
        if data is None:
            data = {}
        self.data = data
        self.methods = methods
    def __str__(self):
        if self.methods:
            parts = [str(self.methods), "$$"]
        else:
            parts = ["$"]
        return " ".join(parts + ["{} =.{}".format(val, key) for key, val in self.data.items()])
    def __repr__(self):
        return "Obj({})".format(repr(self.data))
    def mkunique(self):
        self.data = self.data.copy()
    def set(self, key, val):
        self.data[key] = val
    def get(self, key):
        return self.data[key]

class Fun:
    def __init__(self, words=None):
        if words is None:
            words = []
        self.words = words
    def __str__(self):
        return " ".join(["["] + self.words + ["]"])
    def __repr__(self):
        return "Fun({})".format(repr(self.words))
    def push(self, word):
        self.words.append(word)

class Frame:
    def __init__(self):
        self.stack = []
        self.vars = {}
        self.fundefs = []
    def push(self, val):
        self.stack.append(val)
    def pop(self):
        return self.stack.pop()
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
    def pushfun(self):
        self.fundefs.append(Fun())
    def popfun(self):
        return self.fundefs.pop()
    def call(self, f, xs=None):
        frame = Frame()
        if xs is not None:
            for x in xs:
                frame.push(x)
        frame.eval(f.words)
        return frame.pop()
    def eval(self, words):
        for word in words:
            if word == "[":
                self.pushfun()
                continue
            elif word == "]":
                fun = self.popfun()
                self.push(fun)
                continue
            elif self.fundefs:
                fun = self.fundefs[-1]
                fun.push(word)
                continue

            if word == "'":
                self.mkarr()
            elif word == "$":
                self.mkobj()
            elif word == "$$":
                x = self.pop()
                self.mkobj(methods=x.data)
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
                val = self.call(f, x)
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
            elif word == "%exit":
                exit()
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

if __name__ == '__main__':
    frame = Frame()
    while True:
        text = input(": " if frame.fundefs else "> ")
        words = text.split()
        try:
            frame.eval(words)
        except Exception as e:
            traceback.print_exc()

