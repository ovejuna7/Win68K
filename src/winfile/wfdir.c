/* Adapted from Microsoft Windows File Manager (original_plus), wfdir.c
   CompareDTA and SortDirList. Copyright (c) Microsoft Corporation.
   MIT license, see LICENSE. DOS entries replace XDTA and the HWND sort state.
   Parent navigation lives in the tree, not in a synthetic list entry. */
#include "winfile.h"

static const char *GetExtension(const char *name) {
    const char *dot=0;
    for(;*name;name++) if(*name=='.') dot=name;
    return dot?dot+1:name;
}
static int CompareDTA(const Entry *a,const Entry *b,int sort) {
    if(a->folder!=b->folder) return b->folder-a->folder;
    if(sort==IDD_SIZE && a->size!=b->size) return a->size>b->size?-1:1;
    if(sort==IDD_TYPE) {
        const char *x=GetExtension(a->name),*y=GetExtension(b->name);
        int ret=compare(x,y);
        if(ret) return ret;
        /* Compare stems without modifying directory entries. */
        if(*x) {
            const char *l=a->name,*r=b->name;
            while(l<x-1 && r<y-1) {
                ret=upper(*l++)-upper(*r++);
                if(ret) return ret;
            }
            return (int)(x-l)-(int)(y-r);
        }
    }
    return compare(a->name,b->name);
}

void SortDirList(Entry *items,int count,Entry **order,int sort) {
    if(!count) return;
    order[0]=items;
    for(int i=1;i<count;i++) {
        Entry *item=items+i;
        if(sort==IDD_NAME && CompareDTA(item,order[i-1],sort)>=0) {
            order[i]=item;
            continue;
        }
        /* Binary insertion, using an exclusive upper bound. */
        int low=0,high=i;
        while(low<high) {
            int mid=(high+low)/2;
            if(CompareDTA(item,order[mid],sort)>0) low=mid+1;
            else high=mid;
        }
        for(int j=i;j>low;j--) order[j]=order[j-1];
        order[low]=item;
    }
}
