#ifndef REDE_REGISTRY160_H
#define REDE_REGISTRY160_H
#include <stddef.h>
#include "panel159.h"
#define REG160_KEYS 32u
#define REG160_VALUES 32u
#define REG160_BYTES (32u*40u+32u*108u)
#define REG160_KIND 5u
#define REG374_MAX_VALUES (REG160_VALUES+1u)
#define REG374_DEFAULT_W 560u
#define REG374_DEFAULT_H 300u
#define REG374_LIMIT 4096u
#define REG374_MARGIN 8u
#define REG374_TOP 48u
#define REG374_ROW_TOP 74u
#define REG374_LINE 16u
#define REG374_FOOT 26u
#define REG374_GAP 6u
#define REG374_MIN_W 144u
#define REG379_TREE_TOP 50u
#define REG379_BAR 14u
#define REG374_DATA 192u
#define REG375_VISIBLE 70u
#define REG378_LIMIT (128u*1024u)

enum { REG374_SPLIT=1, REG374_TYPE_EDGE, REG374_DATA_EDGE,
       REG374_SELECT_KEY, REG374_TOGGLE_KEY, REG374_SELECT_VALUE,
       REG374_WHEEL_TREE, REG374_WHEEL_VALUES, REG375_OPEN_VALUE,
       REG375_OK, REG375_CANCEL, REG375_HEX, REG375_DECIMAL,
       REG375_CARET, REG375_RESULT,
       REG377_NEW_KEY=16, REG377_RENAME_KEY, REG377_DELETE_KEY,
       REG377_NEW_SZ, REG377_NEW_BINARY, REG377_NEW_DWORD,
       REG377_RENAME_VALUE, REG377_DELETE_VALUE,
       REG377_CONTEXT_KEY, REG377_CONTEXT_VALUE,
       REG378_IMPORT=26, REG378_EXPORT_ALL, REG378_EXPORT_BRANCH, REG378_RESULT,
       REG379_POPUP=30, REG379_MOVE, REG379_DOWN, REG379_UP, REG379_KEY, REG379_DISMISS,
       REG379_SCROLL_TREE=36, REG379_SCROLL_VALUES, REG379_LEFT_TREE, REG379_LEFT_VALUES };
enum { REG374_LEAF, REG374_OPEN, REG374_CLOSED };
enum { REG375_SAVED, REG375_ONE_COPY, REG375_STORAGE, REG375_CHANGED,
       REG375_FULL, REG375_INVALID, REG377_DUPLICATE, REG377_PROTECTED };
enum { REG375_SZ=1, REG375_BINARY=3, REG375_DWORD=4 };
enum { REG375_BASE_HEX=1, REG375_SELECT_ALL=2 };
enum { REG377_KEY_CREATE=1, REG377_KEY_RENAME, REG377_KEY_DELETE,
       REG377_VALUE_CREATE, REG377_VALUE_RENAME, REG377_VALUE_DELETE, REG378_CONFIRM_IMPORT, REG379_FIND };
enum { REG378_OK, REG378_ONE_COPY, REG378_IO, REG378_CONFLICT, REG378_FULL,
       REG378_SYNTAX, REG378_PROTECTED, REG378_EMPTY, REG378_ENCODING };
/* A read-only copy of the live CM store, not a pointer to kernel memory. */
typedef struct
{
    uint32_t parent;
    char name[32];
    uint32_t reserved;
} reg160_key;
typedef struct
{
    uint32_t key, type, length;
    char name[32];
    unsigned char data[64];
} reg160_value;
typedef struct
{
    char name[32];
    uint8_t depth, branch, reserved[2];
} reg374_tree_row;
typedef struct
{
    char name[32], type[16], data[REG374_DATA];
} reg374_value_row;
typedef struct
{
    uint32_t split, type_x, data_x, right, bottom, rows;
    uint32_t tree_visible, value_visible, tree_selected, value_selected, focus;
    reg374_tree_row tree[REG160_KEYS];
    reg374_value_row values[REG374_MAX_VALUES];
} reg374_view;
typedef struct
{
    uint32_t type, caret, first, flags;
    char name[32], text[REG374_DATA], message[80];
    uint32_t action, menu_mask;
} reg375_dialog;
typedef struct {
    uint32_t x,y,w,h,pixels;
} reg379_popup;
typedef struct {
    uint32_t tree_rows, tree_top, tree_total, value_top, value_total;
    uint32_t tree_left, tree_max, value_left, value_max;
} reg379_scrolls;
typedef struct reg375_edit
{
    uint32_t key, type, before, length; /* before = old length + 1, 0 if absent */
    char name[32];
    unsigned char old_data[64], data[64];
    uint32_t action, parent, stamp;
    char new_name[32];
} reg375_edit;
typedef struct
{
    panel159_wire panel;
    reg374_view view;
    reg375_dialog dialog;
    reg379_popup popup;
    reg379_scrolls scroll;
} reg374_presentation;
typedef struct
{
    panel159_wire panel;
    reg160_key keys[REG160_KEYS];
    reg160_value values[REG160_VALUES];
    reg374_view view;
    reg375_dialog dialog;
    reg379_popup popup;
    reg379_scrolls scroll;
    reg375_edit edit;
    uint32_t import_address, import_size;
} registry160_wire;
_Static_assert(sizeof(reg160_key) == 40, "CM key layout");
_Static_assert(sizeof(reg160_value) == 108, "CM value layout");
_Static_assert(offsetof(registry160_wire,view)==sizeof(panel159_wire)+REG160_BYTES,
               "Registry PE snapshot layout");
_Static_assert(offsetof(reg374_presentation,view)==804 && offsetof(reg374_view,tree)==44 &&
               offsetof(reg374_view,values)==1196 && sizeof(reg374_value_row)==240 &&
               sizeof(reg374_tree_row)==36, "Registry compositor layout");
_Static_assert(offsetof(reg374_presentation,dialog)==9920 &&
               offsetof(reg375_dialog,text)==48 && offsetof(reg375_dialog,message)==240 &&
               offsetof(reg375_dialog,action)==320 && offsetof(reg375_dialog,menu_mask)==324,
               "Registry edit compositor layout");
_Static_assert(offsetof(reg374_presentation,popup)==10248 && offsetof(reg374_presentation,scroll)==10268,"Registry popup compositor layout");

/* CM stores parent IDs and key IDs little-endian in the low byte. */
static inline uint32_t reg377_tree(const unsigned char *cm, unsigned key)
{
    uint32_t mask=1u<<(key-1);
    for (unsigned i=key; i<REG160_KEYS; ++i)
    {
        unsigned parent=cm[i*40];
        if (parent && parent<=i && (mask&(1u<<(parent-1))))
            mask|=1u<<i;
    }
    return mask;
}

static inline int reg377_contains(uint32_t mask, unsigned key)
{
    return key && key<=REG160_KEYS && (mask&(1u<<(key-1)));
}

/* A pending subtree deletion must still describe the tree the user saw. */
static inline uint32_t reg377_stamp(const unsigned char *cm, uint32_t mask)
{
    uint32_t state=2166136261u;
    for (unsigned i=0; i<REG160_KEYS; ++i)
        if (mask&(1u<<i))
            for (unsigned j=0; j<40; ++j) state=(state^cm[i*40+j])*16777619u;
    const unsigned char *v=cm+REG160_KEYS*40;
    for (unsigned i=0; i<REG160_VALUES; ++i, v+=108)
        if (reg377_contains(mask,v[0]))
            for (unsigned j=0; j<108; ++j) state=(state^v[j])*16777619u;
    return state;
}

/* Bound the coordinates and counts returned by the Ring-3 application. */
static inline int reg374_view_valid(const reg374_view *v, unsigned w, unsigned h)
{
    if (w < REG374_MIN_W || h < REG374_ROW_TOP+REG374_FOOT+2*REG379_BAR+2)
        return !v->right && !v->bottom && !v->rows && !v->split && !v->type_x && !v->data_x;
    return v->right == w-REG374_MARGIN && v->bottom == h-REG374_FOOT &&
           v->split >= REG374_MARGIN+24 && v->split <= v->right-48 &&
           v->split+REG374_GAP+2+24 <= v->type_x &&
           v->type_x <= v->right-48-REG379_BAR && v->type_x+24 <= v->data_x &&
           v->data_x <= v->right-24-REG379_BAR && v->rows <= REG374_MAX_VALUES &&
           v->rows <= (v->bottom-REG374_ROW_TOP-2-REG379_BAR)/REG374_LINE &&
           v->tree_visible <= (v->bottom-REG379_TREE_TOP-2-REG379_BAR)/REG374_LINE && v->tree_visible <= REG160_KEYS &&
           v->value_visible <= v->rows && v->focus <= 1 &&
           (v->tree_selected == UINT32_MAX || v->tree_selected < v->tree_visible) &&
           (v->value_selected == UINT32_MAX || v->value_selected < v->value_visible);
}
#endif
