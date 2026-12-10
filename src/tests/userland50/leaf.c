static volatile int counter;
__declspec(dllexport) int leaf(void)
{
    return ++counter;
}
int __stdcall DllMain(void *module, unsigned reason, void *reserved)
{
    (void)module;
    (void)reserved;
    if (reason == 1)
        counter = 40;
    else if (reason == 0)
        counter = 0;
    return 1;
}
