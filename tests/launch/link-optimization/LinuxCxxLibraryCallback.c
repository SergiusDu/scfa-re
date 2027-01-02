/* Compiled as C, separately from the C++ fixture: the call it makes is a frame with no
 * C++ cleanup of its own, so an exception that crosses it was unwound through C.
 * Linked by prove-linux-cxx-library.cmake. */

int scfa_call_through_c(int (*function)(void))
{
    return function();
}
