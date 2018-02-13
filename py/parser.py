
from lexer import Lexer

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

