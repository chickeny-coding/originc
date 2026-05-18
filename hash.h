#ifndef _HASH_H_
#define _HASH_H_

#include "errors.h"
#include <string.h>

typedef char *HashKeyType;
typedef unsigned long long HashValueType;

#define FNV1A_OFFSET    14695981039346656037ULL
#define FNV1A_PRIME     1099511628211ULL
#define HASH_INIT_CAP   16

typedef struct _ListNode
{
    HashKeyType key;
    HashValueType value;
    struct _ListNode *next;
} ListNode;

typedef struct _HashTable
{
    size_t size;
    size_t cap;
    ListNode **bucket;
} HashTable;

bool hash_init(HashTable *const ht)
{
    ht->size = 0;
    ht->cap = HASH_INIT_CAP;
    ht->bucket = (ListNode **)(alloc(ht->cap, sizeof(ListNode *), true));
    return !ht->bucket;
}

/*
    String key must be null-termined.
*/
static HashValueType fnv1a(HashKeyType key)
{
    HashValueType r = FNV1A_OFFSET;
    while (*key)
    {
        r ^= *key;
        r *= FNV1A_PRIME;
        ++key;
    }
    return r;
}

static void hash_rehash(HashTable *const ht)
{
    ht->cap <<= 1;
    ListNode **const bkt = (ListNode **)(alloc(ht->cap, sizeof(ListNode *), true));
    for (size_t i = 0; i < ht->cap >> 1; ++i)
    {
        for (ListNode *j = ht->bucket[i], *t; j; j = t)
        {
            const size_t idx = fnv1a(j->key) % ht->cap;
            t = j->next;
            j->next = bkt[idx];
            bkt[idx] = j;
        }
    }
    free(ht->bucket);
    ht->bucket = bkt;
}

bool hash_insert(HashTable *const ht, const HashKeyType key, const HashValueType value)
{
    const size_t idx = fnv1a(key) % ht->cap;
    ListNode *const node = (ListNode *)(alloc(1, sizeof(ListNode), false));
    if (!node)
    {
        return true;
    }
    node->key = (HashKeyType)(strdup(key));
    if (!node->key)
    {
        free(node);
        err(ERR_MSG_STRDUP, key);
        return true;
    }
    node->value = value;
    node->next = ht->bucket[idx];
    ht->bucket[idx] = node;
    ++ht->size;
    if (ht->size << 2 > ht->cap + (ht->cap << 1))
    {
        hash_rehash(ht);
    }
    return false;
}

/*
    Null value for not saving the result.
*/
bool hash_query(const HashTable *const ht, const HashKeyType key, HashValueType *const value)
{
    const size_t idx = fnv1a(key) % ht->cap;
    for (const ListNode *i = ht->bucket[idx]; i; i = i->next)
    {
        if (!strcmp(i->key, key))
        {
            if (value)
            {
                *value = i->value;
            }
            return false;
        }
    }
    return true;
}

bool hash_remove(const HashTable *const ht, HashKeyType key)
{
    const size_t idx = fnv1a(key) % ht->cap;
    if (!ht->bucket[idx])
    {
        return true;
    }
    if (!strcmp(ht->bucket[idx]->key, key))
    {
        ListNode *const t = ht->bucket[idx];
        ht->bucket[idx] = ht->bucket[idx]->next;
        free(t->key);
        free(t);
        return false;
    }
    for (ListNode *i = ht->bucket[idx]; i->next; i = i->next)
    {
        if (!strcmp(i->next->key, key))
        {
            ListNode *const t = i->next;
            i->next = t->next;
            free(t->key);
            free(t);
            return false;
        }
    }
    return true;
}

void hash_free(HashTable *const ht)
{
    for (size_t i = 0; i < ht->cap; ++i)
    {
        ListNode *t = ht->bucket[i];
        for (; ht->bucket[i]; ht->bucket[i] = ht->bucket[i]->next)
        {
            free(ht->bucket[i]->key);
        }
        free(t);
    }
    free(ht->bucket);
    free(ht);
}

#endif
