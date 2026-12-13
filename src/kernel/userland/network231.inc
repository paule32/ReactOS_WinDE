/* One serialized supervisor owns the filesystem and native networking.
 * The two hive copies commit all three parts of a profile as one generation. */
_Static_assert(sizeof(rede_profile231) == 132, "profile wire size");

static int profile_query231(ul_shell54 *s, rede_net70 *q, unsigned index)
{
    *q = (rede_net70){.version = REDE_NET70_ABI, .op = N231_PROFILE, .peer = index};
    return s->net_call70(q) || q->result || q->length != sizeof(rede_profile231) ||
           q->reserved[0] != N92_ACK0 || q->reserved[1] != N92_ACK1;
}
static void profile_key231(char *key, const u8 *mac, unsigned part)
{
    static const char digits[] = "0123456789ABCDEF";
    key[0] = 'N'; key[1] = 'e'; key[2] = 't';
    for (unsigned j = 0; j < 6; j++)
    {
        key[3 + j * 2] = digits[mac[j] >> 4];
        key[4 + j * 2] = digits[mac[j] & 15];
    }
    key[15] = (char)('A' + part);
    key[16] = 0;
}
static int profile_values231(u8 *snap, const u8 *data, int selection)
{
    if (selection)
        return reg214_set(snap, "NetSelected", 3, data, 6);
    for (unsigned j = 0; j < 3; j++)
    {
        char key[17];
        profile_key231(key, data, j);
        if (reg214_set(snap, key, 3, data + 44 * j, 44))
            return -1;
    }
    return 0;
}
static int profile_disk231(ul_shell54 *s)
{
    rede_request54 q = {0};
    return s->format_pending || s->locked || (!s->mounted && mount(s, &q));
}
static int profile_save231(ul_shell54 *s, unsigned index, int selection)
{
    rede_net70 q;
    u32 seq;
    int which;
    u8 *snap = registry_scratch214;
    if (profile_query231(s, &q, index) || profile_disk231(s) || !s->fs.write ||
        reg214_open(&s->fs, snap, &seq, &which) < 0 ||
        profile_values231(snap, q.data, selection) ||
        reg214_commit(&s->fs, snap, seq, which) < 0)
        return -1;
#if defined(REDE_FREESTANDING) && defined(__i386__)
    u8 *live = (u8 *)(uintptr_t)0x30000u;
    reg214_copy(snap + 4, live, REG214_CM);
    reg214_put(snap, 33);
    if (!profile_values231(snap, q.data, selection))
        reg214_copy(live + 32 * 40, snap + 4 + 32 * 40, 32 * 108);
#endif
    return 0;
}
unsigned ul_network_restore231(ul_shell54 *s)
{
    u32 seq;
    int which;
    u8 *snap = registry_scratch214;
    if (!s->net_call70 || profile_disk231(s) || reg214_load(&s->fs, snap, &seq, &which))
        return 0;
    unsigned restored = 0;
    u8 *sel = reg214_value(snap, "NetSelected", 0);
    for (unsigned i = 0; i < 2; i++)
    {
        rede_net70 q;
        if (profile_query231(s, &q, i))
            continue;
        int selected = sel && reg214_get(sel + 4) == 3 && reg214_get(sel + 8) == 6;
        u8 mac[6];
        reg214_copy(mac, q.data, 6);
        for (unsigned k = 0; selected && k < 6; k++)
            selected = sel[44 + k] == mac[k];
        unsigned j = 0;
        for (; j < 3; j++)
        {
            char key[17];
            profile_key231(key, mac, j);
            u8 *v = reg214_value(snap, key, 0);
            if (!v || reg214_get(v + 4) != 3 || reg214_get(v + 8) != 44)
                break;
            reg214_copy(q.data + j * 44, v + 44, 44);
        }
        if (j != 3)
        {
            if (!selected)
                continue;
            q = (rede_net70){.version = REDE_NET70_ABI, .op = N105_ADAPTERS,
                             .peer = i, .handle = 1};
        }
        else
            q.handle = selected ? 2 : 1;
        if (!s->net_call70(&q) && !q.result)
            restored |= 1u << i;
    }
    return restored;
}
/* Do not persist queries, rejected writes, temporary releases or DNS flushes. */
static int net_config_call231(ul_shell54 *s, rede_net70 *r)
{
    int nic = r->op == N121_NIC_CONFIG || r->op == N159_NIC_CONFIG;
    int selection = r->op == N105_ADAPTERS;
    int save = ((nic || selection || r->op == N105_CONFIG || r->op == N105_ROUTE) && r->handle) ||
               (r->op == N113_DNS_CONTROL && r->handle == 3);
    unsigned index = nic ? r->peer : ~0u;
    int rc = s->net_call70(r);
    if (save && !rc && !r->result && r->reserved[0] == N92_ACK0 && r->reserved[1] == N92_ACK1)
        r->now = profile_save231(s, index, selection) ? N231_VOLATILE : N231_SAVED;
    return rc;
}
