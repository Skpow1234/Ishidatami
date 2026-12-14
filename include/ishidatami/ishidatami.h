/*
 * Ishidatami - retained widgets for the Chakai stack (C17, static library).
 *
 * Core header: version macros, limits and the shared error codes. It does NOT
 * include the widgets; include the per-widget headers you use:
 *   <ishidatami/list.h>, <ishidatami/confirm.h>, <ishidatami/input.h>, <ishidatami/viewport.h>,
 *   <ishidatami/progress.h>, <ishidatami/spinner.h>
 *
 * API status: experimental until v1.0.0 (see docs/contract.md).
 *
 * v0.1.0 (M0): list and confirm.
 * v0.2.0 (M1): input and viewport.
 * v0.2.1: clipping and colour degrading by Irodori >= v0.2.0 (truncate / pad / fit / degrade), optional ellipsis.
 * v0.3.0 (M2): progress bar and tick-driven spinner (Chakai >= v0.2.0 tick commands).
 */
#ifndef ISHIDATAMI_ISHIDATAMI_H
#define ISHIDATAMI_ISHIDATAMI_H

#ifdef __cplusplus
extern "C" {
#endif

/* Keep in sync with project(Ishidatami VERSION ...) in CMakeLists.txt (checked at configure time). */
#define ISHIDATAMI_VERSION_MAJOR 0
#define ISHIDATAMI_VERSION_MINOR 3
#define ISHIDATAMI_VERSION_PATCH 0

/* Largest region (columns / rows) a widget view accepts; larger values are ISHIDATAMI_ERR_ARG. */
#define ISHIDATAMI_MAX_VIEW_WIDTH  1024
#define ISHIDATAMI_MAX_VIEW_HEIGHT 1024
/* Largest region origin (x or y) a widget view accepts (keeps the arithmetic overflow-free). */
#define ISHIDATAMI_MAX_COORD       1000000

/*
 * Functions returning int return a value >= 0 on success (0 for init, the number of
 * bytes written for view) and one of these negative values on failure.
 */
typedef enum {
    ISHIDATAMI_OK         =  0,
    ISHIDATAMI_ERR_ARG    = -1, /* NULL / out-of-range argument */
    ISHIDATAMI_ERR_BUFFER = -2, /* output buffer too small (nothing partial is left in it) */
    ISHIDATAMI_ERR_STATE  = -3  /* the widget struct is inconsistent (hand-edited fields) */
} IshidatamiError;

#ifdef __cplusplus
}
#endif

#endif /* ISHIDATAMI_ISHIDATAMI_H */
