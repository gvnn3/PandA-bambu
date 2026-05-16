/* Minimal HLS smoke-test kernel.
 * Bambu will synthesize this single function into RTL.
 * The same source is also pre-lowered to LLVM IR (adder.ll) so the
 * .ll → bambu → RTL path can be exercised independently of clang invocation. */

unsigned add(unsigned a, unsigned b) { return a + b; }
