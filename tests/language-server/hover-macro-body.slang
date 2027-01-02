//TEST:LANG_SERVER(filecheck=CHECK):

#define ADD_ONE(x) (x + 1)

//HOVER:6,13
int value = ADD_ONE(2);

// The language server answers the hover request with the definition of `ADD_ONE`
// in a Markdown code block. The line of the definition must end at the `)` that is
// the last token of the macro body, with no space after it, and the line that
// closes the code block must be the next line.
//
// The `{{$}}` in the first pattern below is a regular expression that matches only
// at the end of a line. The second pattern must match on the line directly after
// the line that the first pattern matched.
//CHECK: #define ADD_ONE(x) ( x + 1 ){{$}}
//CHECK-NEXT: ```
