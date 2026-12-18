//TEST:LANG_SERVER(filecheck=CHECK):

#define ADD_ONE(x) (x + 1)

//HOVER:6,13
int value = ADD_ONE(2);

// The replacement list ends after the right parenthesis. The hover adds
// exactly one newline between the replacement text and the Markdown fence.
//CHECK: #define ADD_ONE(x) ( x + 1 ){{$}}
//CHECK-NEXT: ```
