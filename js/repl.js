
var rx_int = /^[0-9]$/;

function lex(text){
    var words = [];
    lines = text.trim().split('\n');
    for(var i = 0; i < lines.length; i++){
        var line = lines[i];
        line = line.split('#')[0];
        var new_words = line.split(/\s+/);
        words = words.concat(new_words);
    }
    return words;
}

function Parser(){
    this.current = [];
    this.stack = [];
}
Parser.prototype.done = function(){
    return this.stack.length == 0;
}
Parser.prototype.get = function(){
    if(!this.done()){
        throw new Error("Not done parsing!");
    }
    var previous = this.current;
    this.current = [];
    return previous;
}
Parser.prototype.parse = function(text){
    var words = lex(text);
    for(var i = 0; i < words.length; i++){
        var word = words[i];
        if(word == '('){
            this.stack.push(this.current);
            this.current = [];
        }else if(word == ')'){
            var previous = this.current;
            this.current = this.stack.pop();
            this.current.push(previous);
        }else if(rx_int.test(word)){
            this.current.push(parseInt(word));
        }else{
            this.current.push(word);
        }
    }
}
