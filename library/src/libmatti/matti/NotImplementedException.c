#include "libmatti/matti/NotImplementedException.h"

#include "libmatti/cpw/modlauncher/LogManager.h"

#include <stdlib.h>

static LIBMATTI_NotImplementedHandler not_implemented_handler;

LIBMATTI_NotImplementedHandler LIBMATTI_NotImplementedException_SetHandler(
        LIBMATTI_NotImplementedHandler handler)
{
    LIBMATTI_NotImplementedHandler previous = not_implemented_handler;
    not_implemented_handler = handler;
    return previous;
}

void LIBMATTI_NotImplementedException(const char *symbol)
{
    const char *name = symbol != NULL ? symbol : "<unknown>";
    LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                             "mattiforge: NotImplementedException: {}", name);

    if (not_implemented_handler != NULL)
    {
        not_implemented_handler(name);
        return;
    }

    abort();
}
