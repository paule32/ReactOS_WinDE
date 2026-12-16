#ifdef WIN32
    ? "ReactOS DE GUI"
    #ifdef DOS32
        ? "Inactive in both environments"
    #else
        ? "WIN32 branch"
    #endif
#else
    ? "dBASE Text"
    #ifdef DOS32
        ? "DOS32 branch"
    #else
        ? "Inactive in both environments"
    #endif
#endif
? "Common code"
