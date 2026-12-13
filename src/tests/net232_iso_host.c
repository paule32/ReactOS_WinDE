/* Reuse the production ISO reader, PE loader, packed DLL callback and
 * host page allocator used by the PING tampering test. */
#define main ping_fixture_main232
#include "ping160_iso_host.c"
#undef main
int main(int argc, char **argv)
{
    assert(argc == 2);
    FILE *f = mount_file(argv[1]);
    shell_state54 s = {{&iso}};
    ul_platform43 raw = {0, kd, pa, pf, ph, ma, mf};
    assert(ul_shared_init50(&shared, &raw) && ul_process_init(&ps, &shared.backend));
    unsigned count = 0;
    for (unsigned j = 0; j < sizeof net_apps232 / sizeof net_apps232[0]; j++)
    {
        const struct net_desc232 *app = &net_apps232[j];
        ul32 bases[3];
        for (unsigned area = 0; area < 3; area++)
        {
            char path[36];
            memcpy(path, net_prefix232[area], 24);
            memcpy(path + 24, app->packed[0], 12);
            fprintf(stderr, "Loading %s\n",path);
            assert(!strcmp(network_image232(path), app->packed[area]));
            ul_process *p = ul_spawn_source50(&loader, &ps, &shared.platform, &shared, &fs,
                path, 0, "DBASE      ", attach231, &loader, app_image70, &s);
            assert(p && p->state == UL_READY);
            bases[area] = p->base;
            for (unsigned k = 0; k < area; k++)
                assert(bases[k] != p->base);
            assert(ul_user_range(&shared.platform, p->space, p->entry, 1, 0));
            assert(!ul_user_range(&shared.platform, p->space, p->entry, 1, 1));
            assert(ul_loader_destroy50(&loader) && ul_process_exit(&ps, p->pid, 0) &&
                   ul_process_reap(&ps, p->pid));
            assert(!live);
            for (unsigned i = 1; i < 512; i++)
                assert(!used[i]);
            ul8 *bytes = 0;
            ul32 n = 0;
            memcpy(path, "DBASE      /", 12);
            memcpy(path+12, app->packed[area], 12);
            assert(!app_image70(&s, path, &shared.backend, &bytes, &n) && !bytes && !n);
            count++;
        }
    }
    assert(count == 33);
    fclose(f);
    return 0;
}
