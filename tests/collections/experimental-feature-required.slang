//TEST:SIMPLE(diag=CHECK):

// Checks that importing `slang.collections` without `-experimental-feature` is an error.

import slang.collections;
/*CHECK:
       ^^^^^ 'slang/collections' is an experimental module, need to enable '-experimental-feature' to load this module
*/
