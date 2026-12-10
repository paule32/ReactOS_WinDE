static volatile int value;
__declspec(dllexport) int extra(void)
{
    return value;
}
int __stdcall DllMain(void *module, unsigned reason, void *reserved)
{
    (void)module;
    (void)reserved;
    value = reason == 1 ? 7 : 0;
    return 1;
}
