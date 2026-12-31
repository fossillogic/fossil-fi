/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi (Friendly Interface)
 *
 * High-level widgets (label, button, list, progress, menu, …).
 * These provide the “user-friendly modern curses-like” surface.
 *
 * Licensed under the Apache License, Version 2.0.
 * Author: Michael Gene Brockus (Dreamer)
 * Copyright (C) 2013-Current Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#ifndef FOSSIL_FI_WIDGET_H
#define FOSSIL_FI_WIDGET_H

#include "screen.h"
#include "style.h"
#include "event.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    FOSSIL_FI_WIDGET_LABEL = 0, /**< Non-interactive text, sized to its copied text. */
    FOSSIL_FI_WIDGET_BUTTON,    /**< Pressable text control with a minimum width of four. */
    FOSSIL_FI_WIDGET_PROGRESS,  /**< Horizontal progress bar with a bounded value. */
    FOSSIL_FI_WIDGET_LIST,      /**< Item list; compatibility payload is caller-owned. */
    FOSSIL_FI_WIDGET_INPUT,     /**< Single-line text input buffer. */
    FOSSIL_FI_WIDGET_CHECKBOX,  /**< Toggle control with an owned text label. */
    FOSSIL_FI_WIDGET_MENU,      /**< Menu choice list; compatibility payload is caller-owned. */
    FOSSIL_FI_WIDGET_TEXTBOX,   /**< Scrollable, optionally word-wrapped multi-line text. */
    FOSSIL_FI_WIDGET_SCROLLBAR, /**< Vertical or horizontal viewport scrollbar. */
    FOSSIL_FI_WIDGET_DIALOG,    /**< Modal title/message dialog with buttons. */
    FOSSIL_FI_WIDGET_TABLE,     /**< Headered, selectable grid or table. */
    FOSSIL_FI_WIDGET_RADIO,     /**< Mutually exclusive radio-option group. */
    FOSSIL_FI_WIDGET_SLIDER,    /**< Numeric keyboard/mouse-adjustable slider. */
    FOSSIL_FI_WIDGET_STATUSBAR, /**< Bottom/top fixed status region. */
    FOSSIL_FI_WIDGET_TOOLBAR,   /**< Top/bottom fixed action region. */
    FOSSIL_FI_WIDGET_TABS,      /**< Tab strip with notebook panels. */
    FOSSIL_FI_WIDGET_TREE,      /**< Expandable outline/tree nodes. */
    FOSSIL_FI_WIDGET_GAUGE,     /**< Determinate or indeterminate gauge. */
    FOSSIL_FI_WIDGET_SPINNER,   /**< Indeterminate animated progress indicator. */
    FOSSIL_FI_WIDGET_PROMPT,    /**< Message + single-line input + OK/Cancel. */
    FOSSIL_FI_WIDGET_CONSOLE,   /**< Scrollable output console / log window. */
    FOSSIL_FI_WIDGET_NOTIFY     /**< Transient toast / notification banner. */
} fossil_fi_widget_type_t;

/** Orientation for scrollbars and related controls. */
typedef enum {
    FOSSIL_FI_SCROLLBAR_VERTICAL = 0,
    FOSSIL_FI_SCROLLBAR_HORIZONTAL
} fossil_fi_scrollbar_orientation_t;

/** Standard button sets for modal dialogs. */
typedef enum {
    FOSSIL_FI_DIALOG_OK = 0,
    FOSSIL_FI_DIALOG_OK_CANCEL,
    FOSSIL_FI_DIALOG_YES_NO,
    FOSSIL_FI_DIALOG_YES_NO_CANCEL
} fossil_fi_dialog_buttons_t;

/** Result selected by a dialog. */
typedef enum {
    FOSSIL_FI_DIALOG_RESULT_NONE = 0,
    FOSSIL_FI_DIALOG_RESULT_OK,
    FOSSIL_FI_DIALOG_RESULT_CANCEL,
    FOSSIL_FI_DIALOG_RESULT_YES,
    FOSSIL_FI_DIALOG_RESULT_NO
} fossil_fi_dialog_result_t;

/** Frame drawing styles for a more dimensional ("3D") look. */
typedef enum {
    FOSSIL_FI_FRAME_ASCII = 0,   /**< Classic + - | corners. */
    FOSSIL_FI_FRAME_SINGLE,      /**< Light box-drawing ┌─┐│└┘. */
    FOSSIL_FI_FRAME_DOUBLE,      /**< Double-line ╔═╗║╚╝. */
    FOSSIL_FI_FRAME_ROUNDED,     /**< Rounded ╭─╮│╰╯. */
    FOSSIL_FI_FRAME_HEAVY,       /**< Heavy ┏━┓┃┗┛. */
    FOSSIL_FI_FRAME_SHADOWED,    /**< Single-line frame plus dim shadow. */
    FOSSIL_FI_FRAME_RAISED,      /**< Raised bevel (light top/left, dark bottom/right). */
    FOSSIL_FI_FRAME_SUNKEN       /**< Sunken bevel (dark top/left, light bottom/right). */
} fossil_fi_frame_style_t;


/** A caller-owned/retained tree node used by the tree widget. */
typedef struct fossil_fi_tree_node {
    const char *text;
    bool expanded;
    bool selected;
    struct fossil_fi_tree_node *parent;
    struct fossil_fi_tree_node *children;
    int child_count;
} fossil_fi_tree_node_t;

typedef struct fossil_fi_widget fossil_fi_widget_t;

/**
 * @brief Retained-mode widget state shared by every widget type.
 *
 * Coordinates and dimensions are in screen cells.  `visible` and `enabled`
 * gate drawing and event handling, while `focused` changes presentation (and
 * may be bold).  Only the union member corresponding to `type` is active.
 * Widget constructors own and destroy their documented text/buffer fields;
 * list, menu, table, radio, tabs, and tree payload arrays remain caller-owned
 * unless a constructor documentation explicitly says otherwise.
 */
struct fossil_fi_widget {
    fossil_fi_widget_type_t type; /**< Active widget type and union member. */
    int                     x, y, width, height; /**< Screen-cell position and size. */
    bool                    focused; /**< Whether focus-dependent presentation applies. */
    bool                    visible; /**< Whether draw is permitted. */
    bool                    enabled; /**< Whether event handling and presentation are enabled. */
    fossil_fi_style_t       style; /**< Base style used while drawing. */
    void                   *user_data; /**< Optional application-owned context. */
    /* type-specific payload */
    union {
        struct { char *text; } label; /**< Owned, null-terminated label text. */
        struct { char *text; bool pressed; } button; /**< Owned text and latest pressed state. */
        struct { int value; int max; } progress; /**< Clamped render value and positive maximum. */
        struct { char **items; int count; int selected; } list; /**< Caller-owned compatibility data. */
        struct { char *buffer; size_t capacity; size_t length; int cursor; } input; /**< Owned text-buffer metadata. */
        struct { char *text; bool checked; } checkbox; /**< Owned text and toggle state. */
        struct { char **items; int count; int selected; } menu; /**< Caller-owned compatibility data. */
        struct { char *buffer; size_t capacity; size_t length; int cursor; int scroll_x; int scroll_y; bool word_wrap; } textbox;
        struct { fossil_fi_scrollbar_orientation_t orientation; int value; int max; int viewport; bool horizontal; } scrollbar;
        struct {
            char *title;                          /**< Owned dialog title. */
            char *message;                        /**< Owned dialog message body. */
            fossil_fi_dialog_buttons_t buttons;   /**< Preset button set when custom_count == 0. */
            fossil_fi_dialog_result_t result;     /**< Last confirmed result. */
            bool modal;                           /**< Application-defined modal flag. */
            int selected;                         /**< Currently highlighted button index. */
            char **custom_labels;                 /**< Optional caller-owned multi-option labels. */
            int custom_count;                     /**< Number of custom labels; 0 uses presets. */
        } dialog;
        struct { char **headers; char ***rows; int column_count; int row_count; int selected_row; int selected_column; int sort_column; bool sort_ascending; } table;
        struct { char **labels; int count; int selected; } radio;
        struct { int value; int min; int max; int step; bool mouse_enabled; } slider;
        struct { char *text; } statusbar;
        struct { char **items; int count; int selected; } toolbar;
        struct { char **titles; int count; int selected; } tabs;
        struct { fossil_fi_tree_node_t *root; int selected; int scroll_y; } tree;
        struct { int value; int max; int frame; bool indeterminate; } gauge;
        struct { int frame; } spinner; /**< Current spinner frame index. */
        struct {
            char *message;                        /**< Owned prompt message. */
            char *buffer;                         /**< Owned input buffer. */
            size_t capacity;                      /**< Buffer capacity. */
            size_t length;                        /**< Current text length. */
            int cursor;                           /**< Cursor position in buffer. */
            bool password;                        /**< Mask input characters when true. */
            fossil_fi_dialog_result_t result;     /**< OK or CANCEL when confirmed. */
            int selected;                         /**< 0 = OK, 1 = Cancel. */
        } prompt;
        struct {
            char **lines;                         /**< Owned ring of log lines. */
            int capacity;                         /**< Max lines retained. */
            int count;                            /**< Current number of lines. */
            int head;                             /**< Ring buffer head index. */
            int scroll_y;                         /**< Vertical scroll offset. */
            bool auto_scroll;                     /**< Stick to bottom when new lines arrive. */
            bool show_input;                      /**< Optional single-line input at bottom. */
            char *input_buffer;                   /**< Owned input line buffer (if show_input). */
            size_t input_capacity;
            size_t input_length;
            int input_cursor;
        } console;
        struct {
            char *title;                          /**< Owned short title (optional). */
            char *message;                        /**< Owned notification body. */
            float lifetime_ms;                    /**< Auto-dismiss after this many ms (0 = sticky). */
            float elapsed_ms;                     /**< Time since shown. */
            int priority;                         /**< Higher draws above lower. */
            bool dismissible;                     /**< Can be closed by click/key. */
            bool visible_override;                /**< Application can force hide. */
        } notify;
    } data;
};

/**
 * @brief Create a text box widget with an owned text buffer.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Text-box width in cells.
 * @param height Text-box height in cells.
 * @param text Initial null-terminated text, or null for an empty text box.
 * @param word_wrap Whether text wraps at the text-box boundary.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_textbox_create(fossil_fi_widget_t *w,
                                        int x, int y, int width, int height,
                                        const char *text, bool word_wrap);

/**
 * @brief Create a scrollbar widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Scrollbar width in cells.
 * @param height Scrollbar height in cells.
 * @param orientation Scrollbar orientation.
 * @param max Maximum scroll value.
 * @param viewport Number of visible content units.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_scrollbar_create(fossil_fi_widget_t *w,
                                          int x, int y, int width, int height,
                                          fossil_fi_scrollbar_orientation_t orientation,
                                          int max, int viewport);

/**
 * @brief Create a dialog widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Dialog width in cells.
 * @param height Dialog height in cells.
 * @param title Dialog title text.
 * @param message Dialog message text.
 * @param buttons Buttons to display in the dialog.
 * @param modal Whether the dialog blocks interaction with other widgets.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_dialog_create(fossil_fi_widget_t *w,
                                       int x, int y, int width, int height,
                                       const char *title, const char *message,
                                       fossil_fi_dialog_buttons_t buttons,
                                       bool modal);

/**
 * @brief Create a table widget from caller-owned headers and rows.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Table width in cells.
 * @param height Table height in cells.
 * @param headers Array of column header strings.
 * @param rows Two-dimensional array of row-cell strings.
 * @param column_count Number of columns.
 * @param row_count Number of rows.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_table_create(fossil_fi_widget_t *w,
                                      int x, int y, int width, int height,
                                      char **headers, char ***rows,
                                      int column_count, int row_count);

/**
 * @brief Create a radio-button group widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param labels Caller-owned array of option labels.
 * @param count Number of labels.
 * @param selected Initially selected option index.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_radio_create(fossil_fi_widget_t *w,
                                      int x, int y,
                                      char **labels, int count, int selected);

/**
 * @brief Create a slider widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Slider width in cells.
 * @param min Minimum slider value.
 * @param max Maximum slider value.
 * @param value Initial slider value.
 * @param step Increment used for value changes.
 * @param mouse_enabled Whether mouse interaction is enabled.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_slider_create(fossil_fi_widget_t *w,
                                       int x, int y, int width,
                                       int min, int max, int value, int step,
                                       bool mouse_enabled);

/**
 * @brief Create a status-bar widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Status-bar width in cells.
 * @param text Initial status text.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_statusbar_create(fossil_fi_widget_t *w,
                                          int x, int y, int width,
                                          const char *text);

/**
 * @brief Create a toolbar widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Toolbar width in cells.
 * @param items Caller-owned array of toolbar item strings.
 * @param count Number of toolbar items.
 * @param selected Initially selected item index.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_toolbar_create(fossil_fi_widget_t *w,
                                        int x, int y, int width,
                                        char **items, int count, int selected);

/**
 * @brief Create a tab widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Tab widget width in cells.
 * @param height Tab widget height in cells.
 * @param titles Caller-owned array of tab titles.
 * @param count Number of tabs.
 * @param selected Initially selected tab index.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_tabs_create(fossil_fi_widget_t *w,
                                     int x, int y, int width, int height,
                                     char **titles, int count, int selected);

/**
 * @brief Create a tree widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Tree width in cells.
 * @param height Tree height in cells.
 * @param root Root node of the tree.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_tree_create(fossil_fi_widget_t *w,
                                     int x, int y, int width, int height,
                                     fossil_fi_tree_node_t *root);

/**
 * @brief Create a gauge widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Gauge width in cells.
 * @param max Maximum gauge value.
 * @param indeterminate Whether the gauge shows indeterminate progress.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_gauge_create(fossil_fi_widget_t *w,
                                      int x, int y, int width,
                                      int max, bool indeterminate);

/**
 * @brief Create a spinner widget at a screen position.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @return 0 on success, or -1 for a null widget or allocation failure.
 */
int32_t fossil_fi_widget_spinner_create(fossil_fi_widget_t *w,
                                        int x, int y);

/**
 * @brief Create an owned text label at a screen position.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param text Null-terminated text to copy, or null for an empty label.
 * @return 0 on success, or -1 for a null widget or allocation/text-size failure.
 * @note The label starts visible and enabled.  Its width is the byte length of
 *       `text` and its height is one; `fossil_fi_widget_destroy` frees the copy.
 */
int32_t fossil_fi_widget_label_create(fossil_fi_widget_t *w,
                                      int x, int y, const char *text);

/**
 * @brief Create a visible, enabled button widget.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Button width in cells; must be at least 4.
 * @param text Null-terminated text to copy, or null for no text.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 * @note Height is one and the button starts unpressed.  Its text is owned by
 *       the widget and released by `fossil_fi_widget_destroy`.
 */
int32_t fossil_fi_widget_button_create(fossil_fi_widget_t *w,
                                       int x, int y, int width,
                                       const char *text);

/**
 * @brief Create a visible, enabled progress widget initialized to zero.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Inner representation width plus brackets; must be at least 3.
 * @param max Positive maximum value.
 * @return 0 on success, or -1 for invalid arguments.
 * @note Values below zero and above `max` are clamped only while drawing.
 */
int32_t fossil_fi_widget_progress_create(fossil_fi_widget_t *w,
                                         int x, int y, int width,
                                         int max);

/**
 * @brief Release resources owned by a widget and clear it.
 * @param w Widget to destroy; null is accepted and ignored.
 * @note Strings and input buffers owned by the widget are freed.  List/menu
 *       item arrays remain caller-owned.  The widget is zeroed and not reusable
 *       unless initialized again by a constructor.
 */
void fossil_fi_widget_destroy(fossil_fi_widget_t *w);

/**
 * @brief Draw a widget to a screen using its current state and style.
 * @param w Widget to draw; null is accepted and ignored.
 * @param screen Destination screen; null is accepted and ignored.
 * @note Nothing is drawn unless `visible` is true.  `enabled` removes the
 *       bold draw attribute and `focused` adds it transiently.  Screen bounds
 *       are enforced by the screen implementation.
 */
void fossil_fi_widget_draw(fossil_fi_widget_t *w, fossil_fi_screen_t *screen);

/**
 * @brief Feed one event to a widget.
 * @param w Widget that receives the event.
 * @param ev Event to process.
 * @return true if the event is consumed by the widget; false otherwise.
 * @note Hidden or disabled widgets reject events.  Currently, a focused button
 *       consumes Enter by setting `data.button.pressed`; other widget types
 *       and key states do not consume events.
 */
bool fossil_fi_widget_handle_event(fossil_fi_widget_t *w,
                                   const fossil_fi_event_t *ev);

/**
 * @brief Put one already-constructed cell onto a screen.
 * @param screen Destination screen; null is accepted and ignored.
 * @param y Vertical screen coordinate.
 * @param x Horizontal screen coordinate.
 * @param cell Cell containing its codepoint and style.
 * @return No return value.
 * @note Coordinates outside the int range are rejected before forwarding to
 *       `fossil_fi_screen_put`, which performs final screen-bounds checks.
 */
void fossil_fi_widget_put_cell(fossil_fi_screen_t *screen,
                               int64_t y, int64_t x,
                               const fossil_fi_cell_t *cell);

/**
 * @brief Construct and put one styled character onto a screen.
 * @param screen Destination screen.
 * @param y Vertical screen coordinate.
 * @param x Horizontal screen coordinate.
 * @param ch Unicode codepoint to write.
 * @param style Style to associate with the cell.
 * @return No return value.
 * @note The style pointer must be valid for the duration of the call.
 */
void fossil_fi_widget_put_char(fossil_fi_screen_t *screen,
                               int y, int64_t x, uint32_t ch,
                               const fossil_fi_style_t *style);

/**
 * @brief Draw a rectangular `+`, `-`, `|` frame for a widget.
 * @param screen Destination screen.
 * @param w Widget whose position and dimensions define the frame.
 * @param style Style applied to every frame cell.
 * @return No return value.
 * @note Frames are omitted unless width and height are at least 2.  Corner and
 *       edge characters are generated by this helper and may be screen-clipped.
 */
void fossil_fi_widget_draw_frame(fossil_fi_screen_t *screen,
                                 const fossil_fi_widget_t *w,
                                 const fossil_fi_style_t *style);

/**
 * @brief Draw a widget frame using a named frame style (optional shadow).
 * @param screen Destination screen.
 * @param w Widget whose bounds define the frame.
 * @param style Base style for frame cells.
 * @param frame_style Box-drawing / ASCII / shadowed variant.
 * @param shadow When true (or frame_style is SHADOWED), draw a dim offset shadow.
 * @return Nothing. Frames are omitted unless width and height are at least 2.
 */
void fossil_fi_widget_draw_frame_ex(fossil_fi_screen_t *screen,
                                    const fossil_fi_widget_t *w,
                                    const fossil_fi_style_t *style,
                                    fossil_fi_frame_style_t frame_style,
                                    bool shadow);

/**
 * @brief Assign caller-owned custom multi-option labels to a dialog.
 * @param w Dialog widget to update; null or non-dialog is ignored.
 * @param labels Array of option strings; null clears custom labels.
 * @param count Number of labels; values < 1 clear custom labels.
 * @return 0 on success, -1 for invalid widget type.
 * @note Labels remain caller-owned. selected is clamped to a valid index.
 */
int32_t fossil_fi_widget_dialog_set_options(fossil_fi_widget_t *w,
                                            char **labels, int count);

/**
 * @brief Create a prompt dialog (message + input + OK/Cancel).
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Prompt width in cells; must be at least 10.
 * @param height Prompt height in cells; must be at least 5.
 * @param message Prompt message text to copy, or null.
 * @param default_text Initial input text to copy, or null.
 * @param password When true, draw input characters as '*'.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_prompt_create(fossil_fi_widget_t *w,
                                       int x, int y, int width, int height,
                                       const char *message,
                                       const char *default_text,
                                       bool password);

/**
 * @brief Create a scrollable output console / log window.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Console width in cells.
 * @param height Console height in cells.
 * @param line_capacity Maximum number of log lines to retain (ring buffer).
 * @param show_input When true, reserve a single-line input field at the bottom.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_console_create(fossil_fi_widget_t *w,
                                        int x, int y, int width, int height,
                                        int line_capacity, bool show_input);

/**
 * @brief Append a line to a console widget (copies the text).
 * @param w Console widget; must be FOSSIL_FI_WIDGET_CONSOLE.
 * @param text Null-terminated line to append, or null for an empty line.
 * @return 0 on success, or -1 on error.
 */
int32_t fossil_fi_widget_console_append(fossil_fi_widget_t *w, const char *text);

/**
 * @brief Create a transient notification / toast banner.
 * @param w Widget storage to initialize; must not be null.
 * @param x Horizontal screen-cell coordinate.
 * @param y Vertical screen-cell coordinate.
 * @param width Notification width in cells.
 * @param title Optional short title (copied), or null.
 * @param message Notification body (copied), or null.
 * @param lifetime_ms Auto-dismiss after this many milliseconds (0 = sticky).
 * @param dismissible When true, user can close it with click or key.
 * @return 0 on success, or -1 for invalid arguments or allocation failure.
 */
int32_t fossil_fi_widget_notify_create(fossil_fi_widget_t *w,
                                       int x, int y, int width,
                                       const char *title, const char *message,
                                       float lifetime_ms, bool dismissible);

/**
 * @brief Advance notification lifetime (call from the main loop with dt).
 * @param w Notify widget.
 * @param dt_ms Delta time in milliseconds.
 * @return true if the notification is still visible, false if it has expired.
 */
bool fossil_fi_widget_notify_update(fossil_fi_widget_t *w, float dt_ms);

/**
 * @brief Display a simple terminal menu and return the zero-based choice index.
 * @param prompt Prompt text shown before choices; null omits the prompt.
 * @param choices Array of null-terminated choice strings; null entries render empty.
 * @param num_choices Number of entries in `choices`; must be positive.
 * @return Selected zero-based index, or -1 for invalid input, I/O failure, or cancellation.
 * @note This deprecated compatibility adapter has no screen/canvas parameter.
 *       New retained-mode code should construct a widget and call
 *       `fossil_fi_widget_draw` on a `fossil_fi_screen_t`.
 */
int fossil_fi_widget_display_menu(const char *prompt,
                                  const char *choices[],
                                  int num_choices);

/**
 * @brief Write a terminal percentage bar to standard output.
 * @param progress Percentage to display; clamped to 0 through 100.
 * @return No return value.
 * @note This deprecated compatibility adapter writes immediately and has no
 *       screen/canvas parameter.  A progress widget is preferred for retained UI.
 */
void fossil_fi_widget_show_progress(int progress);

#ifdef __cplusplus
} /* extern "C" */

#include <string>
#include <vector>

namespace fossil::fi {

    class Widget {
    public:
        /**
         * @brief Initialize a text box with an owned text buffer.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Text-box width.
         * @param height Text-box height.
         * @param text Initial text.
         * @param word_wrap Whether to wrap text at the widget boundary.
         * @return Status code from the C API.
         */
        static int32_t textbox(fossil_fi_widget_t& w, int x, int y, int width, int height,
                               const std::string& text, bool word_wrap) {
            return fossil_fi_widget_textbox_create(&w, x, y, width, height,
                                                   text.c_str(), word_wrap);
        }

        /**
         * @brief Initialize a scrollbar.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Scrollbar width.
         * @param height Scrollbar height.
         * @param orientation Scrollbar orientation.
         * @param max Maximum scroll value.
         * @param viewport Number of visible items.
         * @return Status code from the C API.
         */
        static int32_t scrollbar(fossil_fi_widget_t& w, int x, int y, int width, int height,
                                 fossil_fi_scrollbar_orientation_t orientation,
                                 int max, int viewport) {
            return fossil_fi_widget_scrollbar_create(&w, x, y, width, height,
                                                     orientation, max, viewport);
        }

        /**
         * @brief Initialize a dialog.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Dialog width.
         * @param height Dialog height.
         * @param title Dialog title.
         * @param message Dialog message.
         * @param buttons Buttons to display.
         * @param modal Whether the dialog blocks interaction with other widgets.
         * @return Status code from the C API.
         */
        static int32_t dialog(fossil_fi_widget_t& w, int x, int y, int width, int height,
                              const std::string& title, const std::string& message,
                              fossil_fi_dialog_buttons_t buttons, bool modal) {
            return fossil_fi_widget_dialog_create(&w, x, y, width, height,
                                                  title.c_str(), message.c_str(),
                                                  buttons, modal);
        }

        /**
         * @brief Initialize a table from caller-owned headers and rows.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Table width.
         * @param height Table height.
         * @param headers Array of column headers.
         * @param rows Array of row data arrays.
         * @param column_count Number of columns.
         * @param row_count Number of rows.
         * @return Status code from the C API.
         */
        static int32_t table(fossil_fi_widget_t& w, int x, int y, int width, int height,
                             char** headers, char*** rows,
                             int column_count, int row_count) {
            return fossil_fi_widget_table_create(&w, x, y, width, height,
                                                 headers, rows, column_count, row_count);
        }

        /**
         * @brief Initialize a radio-button group from caller-owned labels.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param labels Array of option labels.
         * @param count Number of labels.
         * @param selected Initially selected option index.
         * @return Status code from the C API.
         */
        static int32_t radio(fossil_fi_widget_t& w, int x, int y,
                             char** labels, int count, int selected) {
            return fossil_fi_widget_radio_create(&w, x, y, labels, count, selected);
        }

        /**
         * @brief Initialize a slider.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Slider width.
         * @param min Minimum value.
         * @param max Maximum value.
         * @param value Initial value.
         * @param step Value change per adjustment.
         * @param mouse_enabled Whether mouse input is enabled.
         * @return Status code from the C API.
         */
        static int32_t slider(fossil_fi_widget_t& w, int x, int y, int width,
                              int min, int max, int value, int step,
                              bool mouse_enabled) {
            return fossil_fi_widget_slider_create(&w, x, y, width, min, max, value,
                                                  step, mouse_enabled);
        }

        /**
         * @brief Initialize a status-bar widget.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Status-bar width.
         * @param text Text to display.
         * @return Status code from the C API.
         */
        static int32_t statusbar(fossil_fi_widget_t& w, int x, int y, int width,
                                 const std::string& text) {
            return fossil_fi_widget_statusbar_create(&w, x, y, width, text.c_str());
        }

        /**
         * @brief Initialize a toolbar from caller-owned items.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Toolbar width.
         * @param items Array of item labels.
         * @param count Number of items.
         * @param selected Initially selected item index.
         * @return Status code from the C API.
         */
        static int32_t toolbar(fossil_fi_widget_t& w, int x, int y, int width,
                               char** items, int count, int selected) {
            return fossil_fi_widget_toolbar_create(&w, x, y, width,
                                                   items, count, selected);
        }

        /**
         * @brief Initialize a tab widget from caller-owned titles.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Tab-widget width.
         * @param height Tab-widget height.
         * @param titles Array of tab titles.
         * @param count Number of tabs.
         * @param selected Initially selected tab index.
         * @return Status code from the C API.
         */
        static int32_t tabs(fossil_fi_widget_t& w, int x, int y, int width, int height,
                            char** titles, int count, int selected) {
            return fossil_fi_widget_tabs_create(&w, x, y, width, height,
                                                titles, count, selected);
        }

        /**
         * @brief Initialize a tree widget.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Tree width.
         * @param height Tree height.
         * @param root Root tree node.
         * @return Status code from the C API.
         */
        static int32_t tree(fossil_fi_widget_t& w, int x, int y, int width, int height,
                            fossil_fi_tree_node_t* root) {
            return fossil_fi_widget_tree_create(&w, x, y, width, height, root);
        }

        /**
         * @brief Initialize a gauge widget.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Gauge width.
         * @param max Maximum gauge value.
         * @param indeterminate Whether the gauge should show indeterminate activity.
         * @return Status code from the C API.
         */
        static int32_t gauge(fossil_fi_widget_t& w, int x, int y, int width,
                             int max, bool indeterminate) {
            return fossil_fi_widget_gauge_create(&w, x, y, width, max, indeterminate);
        }

        /**
         * @brief Initialize a spinner widget.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @return Status code from the C API.
         */
        static int32_t spinner(fossil_fi_widget_t& w, int x, int y) {
            return fossil_fi_widget_spinner_create(&w, x, y);
        }

        /**
         * @brief Initialize a label; text is copied and owned until destroy.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param text Label text.
         * @return Status code from the C API.
         */
        static int32_t label(fossil_fi_widget_t& w, int x, int y, const std::string& text) {
            return fossil_fi_widget_label_create(&w, x, y, text.c_str());
        }

        /**
         * @brief Initialize a button; width must be at least 4.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Button width.
         * @param text Button text.
         * @return Status code from the C API.
         */
        static int32_t button(fossil_fi_widget_t& w, int x, int y, int width, const std::string& text) {
            return fossil_fi_widget_button_create(&w, x, y, width, text.c_str());
        }

        /**
         * @brief Initialize a progress widget; width must be at least 3 and max positive.
         * @param w Widget to initialize.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param width Progress-bar width.
         * @param max Maximum progress value.
         * @return Status code from the C API.
         */
        static int32_t progress(fossil_fi_widget_t& w, int x, int y, int width, int max) {
            return fossil_fi_widget_progress_create(&w, x, y, width, max);
        }

        /**
         * @brief Destroy a widget and free resources owned by it.
         * @param w Widget to destroy.
         */
        static void destroy(fossil_fi_widget_t& w) { fossil_fi_widget_destroy(&w); }

        /**
         * @brief Draw a widget using focus and enabled state for presentation.
         * @param w Widget to draw.
         * @param screen Screen to draw onto.
         */
        static void draw(fossil_fi_widget_t& w, Screen& screen) {
            fossil_fi_widget_draw(&w, screen.handle());
        }

        /**
         * @brief Feed an event to a widget.
         * @param w Widget that receives the event.
         * @param ev Event to deliver.
         * @return true if the widget consumed the event; otherwise false.
         */
        static bool handle_event(fossil_fi_widget_t& w, const fossil_fi_event_t& ev) {
            return fossil_fi_widget_handle_event(&w, &ev);
        }

        /**
         * @brief Put a preconstructed styled cell at a screen coordinate.
         * @param screen Screen to modify.
         * @param y Vertical coordinate.
         * @param x Horizontal coordinate.
         * @param cell Styled cell to write.
         */
        static void put_cell(fossil_fi_screen_t& screen, int64_t y, int64_t x,
                             const fossil_fi_cell_t& cell) {
            fossil_fi_widget_put_cell(&screen, y, x, &cell);
        }

        /**
         * @brief Put one Unicode codepoint and style at a screen coordinate.
         * @param screen Screen to modify.
         * @param y Vertical coordinate.
         * @param x Horizontal coordinate.
         * @param ch Unicode codepoint to write.
         * @param style Style to apply.
         */
        static void put_char(fossil_fi_screen_t& screen, int y, int64_t x,
                             uint32_t ch, const fossil_fi_style_t& style) {
            fossil_fi_widget_put_char(&screen, y, x, ch, &style);
        }

        /**
         * @brief Draw a bounded rectangular frame using widget dimensions.
         * @param screen Screen to draw onto.
         * @param w Widget supplying the frame bounds.
         * @param style Style to apply to the frame.
         */
        static void draw_frame(fossil_fi_screen_t& screen, const fossil_fi_widget_t& w,
                               const fossil_fi_style_t& style) {
            fossil_fi_widget_draw_frame(&screen, &w, &style);
        }

        /**
         * @brief Draw a bounded rectangular frame using widget dimensions with extended options.
         * @param screen Screen to draw onto.
         * @param w Widget supplying the frame bounds.
         * @param style Style to apply to the frame.
         * @param frame_style Frame style to use.
         * @param shadow Whether to draw a shadow.
         */
        static void draw_frame_ex(fossil_fi_screen_t& screen, const fossil_fi_widget_t& w,
                                  const fossil_fi_style_t& style,
                                  fossil_fi_frame_style_t frame_style, bool shadow = false) {
            fossil_fi_widget_draw_frame_ex(&screen, &w, &style, frame_style, shadow);
        }

        /**
         * @brief Create a prompt widget.
         * @param w Widget to attach the prompt to.
         * @param x X-coordinate of the prompt.
         * @param y Y-coordinate of the prompt.
         * @param width Width of the prompt.
         * @param height Height of the prompt.
         * @param message Message to display in the prompt.
         * @param default_text Default text for the input field.
         * @param password Whether the input should be treated as a password.
         * @return Result code.
         */
        static int32_t prompt(fossil_fi_widget_t& w, int x, int y, int width, int height,
                              const std::string& message, const std::string& default_text,
                              bool password = false) {
            return fossil_fi_widget_prompt_create(&w, x, y, width, height,
                                                 message.c_str(), default_text.c_str(),
                                                 password);
        }

        /**
         * @brief Create a console widget.
         * @param w Widget to attach the console to.
         * @param x X-coordinate of the console.
         * @param y Y-coordinate of the console.
         * @param width Width of the console.
         * @param height Height of the console.
         * @param line_capacity Maximum number of lines the console can hold.
         * @param show_input Whether to show the input line.
         * @return Result code.
         */
        static int32_t console(fossil_fi_widget_t& w, int x, int y, int width, int height,
                               int line_capacity, bool show_input = false) {
            return fossil_fi_widget_console_create(&w, x, y, width, height,
                                                  line_capacity, show_input);
        }

        /**
         * @brief Append text to a console widget.
         * @param w Console widget.
         * @param text Text to append.
         * @return Result code.
         */
        static int32_t console_append(fossil_fi_widget_t& w, const std::string& text) {
            return fossil_fi_widget_console_append(&w, text.c_str());
        }

        /**
         * @brief Create a notification widget.
         * @param w Widget to attach the notification to.
         * @param x X-coordinate of the notification.
         * @param y Y-coordinate of the notification.
         * @param width Width of the notification.
         * @param title Title text.
         * @param message Message text.
         * @param lifetime_ms Lifetime of the notification in milliseconds.
         * @param dismissible Whether the notification can be dismissed by the user.
         * @return Result code.
         */
        static int32_t notify(fossil_fi_widget_t& w, int x, int y, int width,
                              const char* title, const char* message,
                              float lifetime_ms, bool dismissible) {
            return fossil_fi_widget_notify_create(&w, x, y, width, title, message,
                                                  lifetime_ms, dismissible);
        }

        /**
         * @brief Update a notification widget.
         * @param w Notification widget.
         * @param dt_ms Time delta in milliseconds.
         * @return True if the notification is still active, false otherwise.
         */
        static bool notify_update(fossil_fi_widget_t& w, float dt_ms) {
            return fossil_fi_widget_notify_update(&w, dt_ms);
        }

        /**
         * @brief Set the options for a dialog widget.
         * @param w Dialog widget.
         * @param labels Array of option labels.
         * @param count Number of options.
         * @return Result code.
         */
        static int32_t dialog_set_options(fossil_fi_widget_t& w, char **labels, int count) {
            return fossil_fi_widget_dialog_set_options(&w, labels, count);
        }

        /**
         * @brief Display a terminal menu and return the selected index.
         * @param prompt Prompt text to display.
         * @param choices Menu choices.
         * @return Zero-based index of the selected choice.
         */
        static int display_menu(const std::string& prompt,
                                const std::vector<std::string>& choices) {
            std::vector<const char*> ptrs;
            ptrs.reserve(choices.size());
            for (const auto& s : choices) ptrs.push_back(s.c_str());
            return fossil_fi_widget_display_menu(prompt.c_str(), ptrs.data(),
                                                static_cast<int>(ptrs.size()));
        }

        /**
         * @brief Display a clamped 0--100 percent terminal progress bar.
         * @param progress Percentage to display; clamped to 0 through 100.
         */
        static void show_progress(int progress) {
            fossil_fi_widget_show_progress(progress);
        }
    };

} /* namespace fossil::fi */

#endif /* __cplusplus */

#endif /* FOSSIL_FI_WIDGET_H */
