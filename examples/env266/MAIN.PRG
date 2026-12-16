#define PROJECT 1
#include "inc/config.inc"

#ifdef GUI_MODE
    ? "ReactOS DE GUI"
#else
    ? "dBASE Text"
#endif

#if defined(READY) && LEVEL >= 3
    ? "Nested includes loaded"
#else
    ? "Missing configuration"
#endif
