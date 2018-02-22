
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
            elif c == '-' and self.text[self.pos+1:self.pos+2].isdigit():
                self.eat()
                word = self.get_int()
                return '-' + word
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

