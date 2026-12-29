#ifndef REDE_TVISION_H
#define REDE_TVISION_H
#if defined(_WIN32) && defined(TV_BUILD)
#define TV_API __declspec(dllexport)
#elif defined(_WIN32)
#define TV_API __declspec(dllimport)
#else
#define TV_API
#endif
typedef unsigned int tv_u32;
typedef unsigned short tv_cell;
typedef struct
{
    tv_cell *cells;
    int cols, rows;
} tv_surface;
typedef struct
{
    int x, y, w, h;
} tv_rect;
TV_API void tv_put(tv_surface *, int, int, unsigned char, unsigned char);
TV_API void tv_text(tv_surface *, int, int, const char *, unsigned char, int);
TV_API void tv_frame(tv_surface *, tv_rect, const char *, unsigned char);
TV_API void tv_move(tv_rect *, int, int, int, int);
TV_API int tv_scroll(int, int, int, int);
TV_API void tv_button(tv_surface *, int, int, int, const char *, unsigned char);
TV_API void tv_checkbox(tv_surface *, int, int, int, unsigned char);
TV_API void tv_scrollbar(tv_surface *, int, int, int, int, int, int, int, unsigned char);
TV_API int tv_input(char *, tv_u32, tv_u32 *, unsigned, int);
/* Full-screen character-cell primitives used by SHELL32. Cell clipping
 * explicitly distinguishes workspace from menu/status rows. */
TV_API void TCell(tv_cell *, int, int, int, int, int);
TV_API void TFill(tv_cell *, int, int, int, int, int, int, int);
TV_API void TText(tv_cell *, int, int, const char *, int, int, int);
TV_API void TMenuBar(tv_cell *);
TV_API void TStatusBar(tv_cell *);
TV_API void TFrame(tv_cell *, int, int, int, int, int, int);
TV_API void TButton(tv_cell *, int, int, int, const char *, int, int, int);
/* face = independent VGA text attribute; viewport background nibble is used
 * for the black half-block shadow. The legacy TButton ABI is unchanged. */
TV_API void TButtonEx(tv_cell *, int, int, int, const char *, int, int, int, int);
TV_API void TEditorInsert(unsigned char *, int, int, const unsigned char *, int);
TV_API void TEditorErase(unsigned char *, int, int, int);
/* UTF-8 bytes before the caret -> zero-based row and visible cell column. */
TV_API void TEditorCoords(const unsigned char *, int, int *, int *);
/* Desktop accessories, modal per shell instance. */
TV_API void TGadgetOpen(int, unsigned);
TV_API int TGadgetActive(void);
TV_API int TGadgetCount(void);
TV_API int TGadgetFocus(int); /* raise an existing kind; 0 if not open */
TV_API void TGadgetBlur(void);
TV_API int TGadgetKey(unsigned, unsigned);
TV_API int TGadgetMouse(int, int, int, int);
TV_API void TGadgetDraw(tv_cell *);
/* Set the workspace shared by accessory placement, input and rendering. */
TV_API void TGadgetSetDesktop(int cols, int rows);
TV_API void TGadgetDrawSurface(tv_surface *);
/* TWindow: value-based bounds, no pointers to another process. */
typedef struct
{
    tv_rect bounds;
    unsigned char attr;
} TWindow;
/* Per-instance zoom state; separate to preserve the original TWindow ABI.
 * Initialize to zero alongside each new TWindow. */
typedef struct
{
    tv_rect normal;
    int maximized;
} TWindowZoom;
TV_API int TWindowToggleMaximize(TWindow *, TWindowZoom *);
TV_API void TWindowInit(TWindow *, int, int, int, int, unsigned char);
TV_API void TWindowMove(TWindow *, int, int);
TV_API void TWindowDraw(tv_cell *, const TWindow *, const char *);
TV_API int TWindowContains(const TWindow *, int, int);
TV_API void TWindowPut(tv_cell *, const TWindow *, int, int, int, int);
TV_API int TWindowChildBounds(const TWindow *, int, int, int, int, tv_rect *);
/* Explicit surface geometry: clipped workspace, no fixed 80-column stride.
 * Legacy TWindow/TCell entry points remain binary compatible. */
TV_API void TFillSurface(tv_surface *, int, int, int, int, int, int);
TV_API void TTextSurface(tv_surface *, int, int, const char *, int, int);
TV_API void TButtonSurface(tv_surface *, int, int, int, const char *, int, int, int);
TV_API void TWindowMoveEx(TWindow *, int, int, int, int);
TV_API void TWindowInitEx(TWindow *, int, int, int, int, unsigned char, int, int);
TV_API int TWindowContainsEx(const TWindow *, int, int, int, int);
TV_API void TWindowDrawEx(tv_surface *, const TWindow *, const char *);
TV_API int TWindowToggleMaximizeEx(TWindow *, TWindowZoom *, int, int);
#endif
