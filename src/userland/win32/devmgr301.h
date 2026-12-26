#ifndef DEVMGR301_H
#define DEVMGR301_H
#include "devmgr295.h"
typedef struct { unsigned category, index; } dev301_node;
static inline unsigned dev301_category(unsigned cls){switch(cls>>24){case 1:return 0;case 2:return 1;case 3:return 2;case 4:return 3;case 6:return 4;case 12:return 5;default:return 6;}}
static inline unsigned dev301_tree(const dev295_snapshot *s,unsigned expanded,dev301_node *out){unsigned n=0,count=s->count>64?64:s->count;for(unsigned c=0;c<7;c++){out[n++]=(dev301_node){c,~0u};if(expanded&(1u<<c))for(unsigned i=0;i<count;i++)if(dev301_category(s->rows[i].cls)==c)out[n++]=(dev301_node){c,i};}return n;}
#endif
