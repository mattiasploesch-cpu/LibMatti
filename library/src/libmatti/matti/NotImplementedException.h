// MattiForge runtime for generated Java API stubs.
//
// tools/generate_libmatti_api.py writes one stub per public/protected Java
// method that has no C implementation yet. Calling such a stub logs the Java
// symbol and then aborts by default. A host (or a test) can install a handler
// to observe the call without terminating the process.

#ifndef LIBMATTI_MATTI_NOT_IMPLEMENTED_EXCEPTION_H
#define LIBMATTI_MATTI_NOT_IMPLEMENTED_EXCEPTION_H

#ifdef __cplusplus
extern "C" {
#endif

// Optional hook. It is called after the error has been logged. Returning from
// the hook lets the generated stub return its default value; the default hook
// is NULL, which aborts.
typedef void (*LIBMATTI_NotImplementedHandler)(const char *symbol);

// Java: throw new NotImplementedException(symbol)
void LIBMATTI_NotImplementedException(const char *symbol);

// Installs/clears the process-wide hook. Passing NULL restores abort().
LIBMATTI_NotImplementedHandler LIBMATTI_NotImplementedException_SetHandler(
        LIBMATTI_NotImplementedHandler handler);

#ifdef __cplusplus
}
#endif

#endif
