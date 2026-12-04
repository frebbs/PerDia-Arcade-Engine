/* =============================================================================
 * core/sort.h: sorting an array in place, without allocating
 *
 * WHY NOT SDL_qsort. SDL_qsort allocates a copy of one element (its pivot)
 * on every call: harmless at load time, but a sort done every frame (the
 * painter's faces) then breaks the rule "no
 * malloc in the game loop" (core/heapcount.h counts it). sort_array is a
 * HEAPSORT: it builds a heap (each parent "larger" than its two children,
 * by 'compare') in the array itself, then moves the largest to the end, one
 * by one. O(n log n) always, no recursion, and nothing but a few bytes of
 * stack: elements are swapped through a small buffer, in pieces.
 *
 * NOT STABLE: two elements that compare equal may come out in either order.
 * Give 'compare' a last tie-breaker (an index) when the order matters.
 *
 * Example (from src/render3d/painter3d.c):
 *     sort_array(p->items, (size_t)p->count, sizeof p->items[0], farther_first);
 * ============================================================================= */
#pragma once

#include <stddef.h>

/* Sorts 'count' elements of 'size' bytes at 'base' so that 'compare' (as
 * for qsort: negative, 0 or positive) never finds one larger than the next. */
void sort_array(void *base, size_t count, size_t size, int (*compare)(const void *, const void *));
