// limit the size of printf
#pragma printf = "%s %c %d %X"
// #pragma printf = "%s %c %d %X %p"

// room for one exit function
#pragma output CLIB_EXIT_STACK_SIZE = 1

// create heap of given site
#pragma output CLIB_MALLOC_HEAP_SIZE = 0
// #pragma output CLIB_MALLOC_HEAP_SIZE = 512
