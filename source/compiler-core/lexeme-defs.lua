-- The lexer gives each recognized lexeme a concrete class. The parser can
-- also match a group such as `NumericLiteral` to accept an integer or floating-point literal.
local function defineLexemeClasses(_ENV)
    Lexeme = LexemeClass{abstract = true}
    Trivia = LexemeClass{Lexeme, abstract = true}
    Comment = LexemeClass{Trivia, abstract = true}
    Token = LexemeClass{Lexeme, abstract = true}
    Literal = LexemeClass{Token, abstract = true}
    NumericLiteral = LexemeClass{Literal, abstract = true}
    Punctuation = LexemeClass{Token, abstract = true}

    EndOfFile = LexemeClass{Token, "end of file"}
    EndOfDirective = LexemeClass{Token, "end of line"}
    Invalid = LexemeClass{Token, "invalid character"}
    Identifier = LexemeClass{Token, "identifier"}
    IntegerLiteral = LexemeClass{NumericLiteral, "integer literal"}
    FloatingPointLiteral = LexemeClass{NumericLiteral, "floating-point literal"}
    StringLiteral = LexemeClass{Literal, "string literal"}
    CharLiteral = LexemeClass{Literal, "character literal"}

    WhiteSpace = LexemeClass{Trivia, "whitespace"}
    NewLine = LexemeClass{Trivia, "end of line"}
    LineComment = LexemeClass{Comment, "line comment"}
    BlockComment = LexemeClass{Comment, "block comment"}

    Semicolon = LexemeClass{Punctuation, "';'"}
    Comma = LexemeClass{Punctuation, "','"}
    Dot = LexemeClass{Punctuation, "'.'"}
    DotDot = LexemeClass{Punctuation, "'..'"}
    Ellipsis = LexemeClass{Punctuation, "'...'"}
    LBrace = LexemeClass{Punctuation, "'{'"}
    RBrace = LexemeClass{Punctuation, "'}'"}
    LBracket = LexemeClass{Punctuation, "'['"}
    RBracket = LexemeClass{Punctuation, "']'"}
    LParent = LexemeClass{Punctuation, "'('"}
    RParent = LexemeClass{Punctuation, "')'"}
    OpAssign = LexemeClass{Punctuation, "'='"}
    OpAdd = LexemeClass{Punctuation, "'+'"}
    OpSub = LexemeClass{Punctuation, "'-'"}
    OpMul = LexemeClass{Punctuation, "'*'"}
    OpDiv = LexemeClass{Punctuation, "'/'"}
    OpMod = LexemeClass{Punctuation, "'%'"}
    OpNot = LexemeClass{Punctuation, "'!'"}
    OpBitNot = LexemeClass{Punctuation, "'~'"}
    OpLsh = LexemeClass{Punctuation, "'<<'"}
    OpRsh = LexemeClass{Punctuation, "'>>'"}
    OpEql = LexemeClass{Punctuation, "'=='"}
    OpNeq = LexemeClass{Punctuation, "'!='"}
    OpGreater = LexemeClass{Punctuation, "'>'"}
    OpLess = LexemeClass{Punctuation, "'<'"}
    OpGeq = LexemeClass{Punctuation, "'>='"}
    OpLeq = LexemeClass{Punctuation, "'<='"}
    OpAnd = LexemeClass{Punctuation, "'&&'"}
    OpOr = LexemeClass{Punctuation, "'||'"}
    OpBitAnd = LexemeClass{Punctuation, "'&'"}
    OpBitOr = LexemeClass{Punctuation, "'|'"}
    OpBitXor = LexemeClass{Punctuation, "'^'"}
    OpInc = LexemeClass{Punctuation, "'++'"}
    OpDec = LexemeClass{Punctuation, "'--'"}
    OpAddAssign = LexemeClass{Punctuation, "'+='"}
    OpSubAssign = LexemeClass{Punctuation, "'-='"}
    OpMulAssign = LexemeClass{Punctuation, "'*='"}
    OpDivAssign = LexemeClass{Punctuation, "'/='"}
    OpModAssign = LexemeClass{Punctuation, "'%='"}
    OpShlAssign = LexemeClass{Punctuation, "'<<='"}
    OpShrAssign = LexemeClass{Punctuation, "'>>='"}
    OpAndAssign = LexemeClass{Punctuation, "'&='"}
    OpOrAssign = LexemeClass{Punctuation, "'|='"}
    OpXorAssign = LexemeClass{Punctuation, "'^='"}
    QuestionMark = LexemeClass{Punctuation, "'?'"}
    Colon = LexemeClass{Punctuation, "':'"}
    RightArrow = LexemeClass{Punctuation, "'->'"}
    DoubleRightArrow = LexemeClass{Punctuation, "'=>'"}
    At = LexemeClass{Punctuation, "'@'"}
    Dollar = LexemeClass{Punctuation, "'$'"}
    DollarDollar = LexemeClass{Punctuation, "'$$'"}
    Pound = LexemeClass{Punctuation, "'#'"}
    PoundPound = LexemeClass{Punctuation, "'##'"}
    Scope = LexemeClass{Punctuation, "'::'"}
    CompletionRequest = LexemeClass{Punctuation, "'#?'"}
end

-- The first entry is the parent. A concrete class supplies a description
-- for diagnostics as the second entry.
local function lexemeClass(specification)
    return {
        parent = specification[1],
        description = specification[2],
        isAbstract = specification.abstract == true,
        children = {},
    }
end

local classesByName = {}

-- The declarations above name each parent before its children. We can
-- build the hierarchy as we read the declarations and visit siblings in
-- the order they are declared.
local function declareClass(_, name, class)
    assert(not classesByName[name], "duplicate lexeme class: " .. name)
    if not class.isAbstract then
        assert(type(class.description) == "string", "missing description for " .. name)
    end

    if name == "Lexeme" then
        assert(class.parent == nil, "Lexeme must be the root")
        assert(class.isAbstract, "Lexeme must be abstract")
    else
        local parent = assert(class.parent, "missing parent for " .. name)
        assert(parent.isAbstract, "parent must be abstract: " .. name)
        table.insert(parent.children, class)
    end

    class.name = name
    classesByName[name] = class
end

defineLexemeClasses(setmetatable({ LexemeClass = lexemeClass }, {
    __index = classesByName,
    __newindex = declareClass,
}))

local classes = {}
local concreteClasses = {}

-- We assign tags to concrete classes during a depth-first traversal. For
-- example, the consecutive tags for `IntegerLiteral` and `FloatingPointLiteral`
-- let the compiler recognize a `NumericLiteral` with one range test.
--
-- Compiled modules store these concrete tag values. Changing the values
-- requires a new module format version.
local function assignTagRange(class)
    table.insert(classes, class)
    class.firstTagIndex = #concreteClasses + 1

    if class.isAbstract then
        for _, child in ipairs(class.children) do
            assignTagRange(child)
        end
        assert(class.firstTagIndex <= #concreteClasses, "no concrete subclasses of " .. class.name)
    else
        table.insert(concreteClasses, class)
    end

    class.tagCount = #concreteClasses - class.firstTagIndex + 1
end

assignTagRange(classesByName.Lexeme)
assert(#concreteClasses < 256, "LexemeTypeTag needs room for Count in uint8_t")

-- Determines whether `base` is a proper ancestor of `class`.
local function derivesFrom(class, base)
    local parent = class.parent
    while parent do
        if parent == base then
            return true
        end
        parent = parent.parent
    end
    return false
end

return {
    classes = classes,
    concreteClasses = concreteClasses,
    root = classesByName.Lexeme,
    trivia = classesByName.Trivia,
    token = classesByName.Token,
    derivesFrom = derivesFrom,
}
