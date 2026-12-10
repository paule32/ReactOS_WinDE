__declspec(dllimport) int leaf(void);
__declspec(dllexport) int parent(void)
{
    return leaf();
}
int __stdcall DllMain(void *module, unsigned reason, void *reserved)
{
    (void)module;
    (void)reserved;
    return reason != 1 || leaf() == 41;
}
