/**
 * \file        msgBox.c
 * \brief       Message box helper functions.
 * \copyright   Copyright (C) 2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES ************************************************************/

#include "dialogSupport.h"
#include "cfgSettings.h"
#include "msgBox.h"

#include <stdarg.h>



/* LOCAL FUNCTION DECLARATIONS **********************************************/

static gint msgBoxAny (
    GtkWidget* parent, GtkMessageType type, GtkButtonsType buttons,
    const char* title, const char* secondary, const char* format, ...);

static gint msgBoxAnyVaList (
    GtkWidget* parent, GtkMessageType type, GtkButtonsType buttons,
    const char* title, const char* secondary, const char* format, va_list args);



/* LOCAL CONSTANT DEFINITIONS ***********************************************/

#define MSG_BOX_OBJREF_ENTRY_FLOAT  "msgBoxEntryFloat"



/* LOCAL FUNCTION DEFINITIONS ***********************************************/


/* FUNCTION *****************************************************************/
/** Base ask/warn/error dialog.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param type         GTK dialog type.
 *  \param buttons      GTK buttons to show/regard.
 *  \param title        Window title.
 *  \param secondary    Secondary text, which might be \c NULL.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 *  \return             GTK response values from gtk_dialog_run(),
 *                      for example \c GTK_RESPONSE_YES.
 ****************************************************************************/
static gint msgBoxAny (
    GtkWidget* parent, GtkMessageType type, GtkButtonsType buttons,
    const char* title, const char* secondary, const char* format, ...)
{
    gint ack;
    va_list args;

    va_start (args, format);
    ack = msgBoxAnyVaList (parent, type, buttons, title, secondary, format, args);
    va_end (args);

    return ack;
} /* msgBoxAny() */



/* FUNCTION *****************************************************************/
/** Base ask/warn/error dialog.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param type         GTK dialog type.
 *  \param buttons      GTK buttons to show/regard.
 *  \param title        Window title.
 *  \param secondary    Secondary text, which might be \c NULL.
 *  \param format       Printf like format string.
 *  \param args         \c va_list arguments associated with format string.
 *
 *  \return             GTK response values from gtk_dialog_run(),
 *                      for example \c GTK_RESPONSE_YES.
 ****************************************************************************/
static gint msgBoxAnyVaList (
    GtkWidget* parent, GtkMessageType type, GtkButtonsType buttons,
    const char* title, const char* secondary, const char* format, va_list args)
{
    int ack;
    char* msg;
    GtkWidget* dialog;

    msg = g_strdup_vprintf (format, args);
    dialog = gtk_message_dialog_new_with_markup (
        GTK_WINDOW (parent), GTK_DIALOG_DESTROY_WITH_PARENT,
        type, buttons, msg);
    g_free (msg);

    gtk_window_set_title (GTK_WINDOW (dialog), title);

    if (secondary != NULL)
    {
        gtk_message_dialog_format_secondary_text (
            GTK_MESSAGE_DIALOG (dialog), "%s", secondary);
    } /* if */

#if GTK_CHECK_VERSION(3, 12, 0)
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    /*
     * NOTE: Implements a workaround for weird GtkMessageDialog action area
     *       buttons (very big, no border, no gap), since GTK 3.12.  On the
     *       other hand gtk_dialog_get_action_area() is deprecated too (since
     *       GTK 3.12), but will compile up to GTK 4.0, hopefully ;-)
     */
    {
        GtkWidget *area = gtk_dialog_get_action_area (GTK_DIALOG (dialog));
        gtk_widget_set_hexpand (area, FALSE);
        gtk_container_set_border_width (
            GTK_CONTAINER (area), GUI_DIALOG_BORDER_WIDTH);
        gtk_button_box_set_layout (GTK_BUTTON_BOX (area), GTK_BUTTONBOX_SPREAD);
G_GNUC_END_IGNORE_DEPRECATIONS
    }
#endif

    ack = gtk_dialog_run (GTK_DIALOG (dialog));
    gtk_widget_destroy (dialog);

    return ack;
} /* msgBoxAnyVaList() */



/* EXPORTED FUNCTION DEFINITIONS ********************************************/


/* FUNCTION *****************************************************************/
/** Yes/No question message box.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 *  \return             GTK response values from gtk_dialog_run(),
 *                      for example \c GTK_RESPONSE_YES.
 ****************************************************************************/
gint msgBoxAsk (GtkWidget* parent, const char* format, ...)
{
    va_list args;
    gint ack;

    va_start (args, format);
    ack = msgBoxAnyVaList (parent, GTK_MESSAGE_WARNING, GTK_BUTTONS_YES_NO,
                           _("Question"), NULL, format, args);
    va_end (args);

    return ack;
} /* msgBoxAsk() */


/* FUNCTION *****************************************************************/
/** Generic warning message box.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 ****************************************************************************/
void msgBoxWarn (GtkWidget* parent, const char* format, ...)
{
    va_list args;

    va_start (args, format);
    msgBoxAnyVaList (parent, GTK_MESSAGE_WARNING, GTK_BUTTONS_CLOSE,
                     _("Warning"), NULL, format, args);
    va_end (args);
} /* msgBoxWarn() */


/* FUNCTION *****************************************************************/
/** Generic error message box.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 ****************************************************************************/
void msgBoxError (GtkWidget* parent, const char* format, ...)
{
    va_list args;

    va_start (args, format);
    msgBoxAnyVaList (parent, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE,
                     _("Error"), NULL, format, args);
    va_end (args);
} /* msgBoxError() */



/* FUNCTION *****************************************************************/
/** File error message box.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param err          GLib error pointer, which might be \c NULL.
 *  \param format       Printf like format string, contaning a single '%s'.
 *  \param filename     Filename in filesystem coding (must not be UTF-8),
 *                      which is used as argument into the format string.
 *
 ****************************************************************************/
void msgBoxFileErr (GtkWidget* parent, const GError *err, const char* format,
                    const char* filename)
{
    char* utf8name = NULL;

    if (filename != NULL)
    {
        utf8name = g_filename_to_utf8 (filename, -1, NULL, NULL, NULL);
    } /* if */

    if (utf8name == NULL)               /* may be an UTF-8 conversion error */
    {
        utf8name = g_strdup (_("<i>Unknown</i>"));
    } /* if */

    msgBoxAny (parent, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE,
               _("Error"), err ? err->message : NULL, format, utf8name);

    g_free (utf8name);
} /* msgBoxFileErr() */



/* FUNCTION *****************************************************************/
/** A little (message box) dialog, which allows to change a float value.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param title        Title of window.
 *  \param name         Label to put before the \c GtkEntry text field.
 *  \param comment      An introduction displayed at top of the dialog (may be
 *                      NULL, then nothing is displayed at top position).
 *  \param pResult      Pointer to result buffer, which must be initialized
 *                      with a default value.
 *
 *  \return             TRUE on success, FALSE if the user has canceled.
 ****************************************************************************/
BOOL msgBoxEditFloat (GtkWidget *parent, char *title, char *name,
                      char *comment, double *pResult)
{
    BOOL ret;
    GtkWidget *label, *entry, *hbox;

    GtkWidget *dialog = dlgNewDialog (parent, title);
    GtkWidget *vbox = gtk_dialog_get_content_area (GTK_DIALOG (dialog));

    /* comment text widget, a label */
    if (comment != NULL)
    {
        label = gtk_label_new (comment);
        gtk_label_set_max_width_chars (GTK_LABEL (label), 32);
        gtk_label_set_line_wrap (GTK_LABEL (label), TRUE);
        gtk_label_set_use_markup (GTK_LABEL (label), TRUE);
        gtk_box_pack_start (GTK_BOX (vbox), label, FALSE, FALSE, 0);
    } /* if */

    /* horizontal box used for GtkEntry widget and associated GtkLabel */
    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, GUI_DIALOG_CHILD_HSPACING);
    gtk_box_pack_start (GTK_BOX (vbox), hbox, FALSE, FALSE, 0);

    /* right-aligned label at front, followed by GtkEntry */
    entry = gtk_entry_new ();
    label = dlgNewLabel (name, GTK_ALIGN_END, entry);
    gtk_box_pack_start (GTK_BOX (hbox), label, FALSE, FALSE, 0);

    /* then add entry field (and it's value) */
    gtk_box_pack_start (GTK_BOX (hbox), entry, FALSE, FALSE, 0);
    gtk_entry_set_width_chars (GTK_ENTRY (entry), GUI_ENTRY_FLOAT_MAXWIDTH);
    gtk_entry_set_activates_default (GTK_ENTRY (entry), TRUE);
    HOOKUP_OBJREF (dialog, entry, MSG_BOX_OBJREF_ENTRY_FLOAT);
    dlgSetFloat (dialog, MSG_BOX_OBJREF_ENTRY_FLOAT, 1.0, *pResult);

    { /* action area (buttons) */
        static const DLG_ACTION_BTN actions[] =
        {
            {GUI_BUTTON_LABEL_CANCEL_MSGID, GUI_BUTTON_IMAGE_CANCEL, GTK_RESPONSE_CANCEL},
            {GUI_BUTTON_LABEL_OK_MSGID, GUI_BUTTON_IMAGE_OK, GTK_RESPONSE_OK}
        };

        dlgAddActionButtons (dialog, GTK_RESPONSE_OK,
                             N_ELEMENTS (actions), actions);
    }

    gtk_widget_show_all (dialog);

    do
    {
        if (gtk_dialog_run (GTK_DIALOG (dialog)) == GTK_RESPONSE_CANCEL)
        {
            HOOKUP_OBJUNREF (dialog, NULL, MSG_BOX_OBJREF_ENTRY_FLOAT);
            gtk_widget_destroy (dialog);
            return FALSE;
        } /* if */

        ret = dlgGetFloat (dialog, MSG_BOX_OBJREF_ENTRY_FLOAT,
                           -DBL_MAX, DBL_MAX, 1.0, pResult);
    } while (!ret);


    HOOKUP_OBJUNREF (dialog, NULL, MSG_BOX_OBJREF_ENTRY_FLOAT);
    gtk_widget_destroy (dialog);

    return ret;
} /* msgBoxEditFloat() */
