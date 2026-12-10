#include "module_manager.h"
static int eq(const char *a, const char *b)
{
    if (!a || !b)
        return 0;
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}
int kmod_find91(const kmod_manager91 *m, const char *n)
{
    if (!m || !n)
        return -1;
    for (unsigned i = 0; i < m->count; i++)
        if (eq(m->slots[i].name, n))
            return (int)i;
    return -1;
}
int kmod_register91(kmod_manager91 *m, const kmod91 *s)
{
    if (!m || !s || !s->name || !*s->name || !s->start || !s->stop || m->count >= KMOD_MAX ||
        kmod_find91(m, s->name) >= 0)
        return -1;
    unsigned i = m->count++;
    m->slots[i] = *s;
    m->slots[i].refs = m->slots[i].pins = m->slots[i].state = m->slots[i].owners = 0;
    return (int)i;
}
static int release(kmod_manager91 *m, unsigned i)
{
    kmod91 *s = &m->slots[i];
    if (s->state != 2 || !s->refs)
        return -1;
    if (s->refs > 1)
    {
        s->refs--;
        return 0;
    }
    if (s->pins || s->stop(s->ctx))
        return -1;
    s->refs = s->state = 0;
    for (unsigned j = KMOD_DEPS; j > 0; j--)
    {
        const char *n = s->deps[j - 1];
        if (n)
        {
            int k = kmod_find91(m, n);
            if (k >= 0 && release(m, (unsigned)k))
                m->slots[k].owners++;
        }
    }
    return 0;
}
static int acquire(kmod_manager91 *m, unsigned i)
{
    kmod91 *s = &m->slots[i];
    if (s->state == 1)
        return -1;
    if (s->state == 2)
    {
        if (s->refs == ~0u)
            return -1;
        s->refs++;
        return 0;
    }
    s->state = 1;
    unsigned j = 0;
    for (; j < KMOD_DEPS; j++)
    {
        if (!s->deps[j])
            continue;
        int k = kmod_find91(m, s->deps[j]);
        if (k < 0 || acquire(m, (unsigned)k))
            goto fail;
    }
    if (s->start(s->ctx))
        goto fail;
    s->state = 2;
    s->refs = 1;
    return 0;
fail:
    while (j)
    {
        const char *n = s->deps[--j];
        if (n)
        {
            int k = kmod_find91(m, n);
            if (k >= 0 && release(m, (unsigned)k))
                m->slots[k].owners++;
        }
    }
    s->state = 0;
    return -1;
}
int kmod_load91(kmod_manager91 *m, unsigned i)
{
    if (!m || i >= m->count || m->slots[i].owners == ~0u || acquire(m, i))
        return -1;
    m->slots[i].owners++;
    return 0;
}
int kmod_unload91(kmod_manager91 *m, unsigned i)
{
    if (!m || i >= m->count || !m->slots[i].owners || release(m, i))
        return -1;
    m->slots[i].owners--;
    return 0;
}
int kmod_pin91(kmod_manager91 *m, unsigned i)
{
    if (!m || i >= m->count || m->slots[i].state != 2 || m->slots[i].pins == ~0u)
        return -1;
    m->slots[i].pins++;
    return 0;
}
int kmod_unpin91(kmod_manager91 *m, unsigned i)
{
    if (!m || i >= m->count || !m->slots[i].pins)
        return -1;
    m->slots[i].pins--;
    return 0;
}
