/**
 * \file        dialogSupport.c
 * \brief       Dialog helper functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "dialogSupport.h"
#include "cfgSettings.h"

#include <float.h>  /* DBL_DIG */
#include <stdlib.h>
#include <stdarg.h>
#include <errno.h>
#include <glib.h>


/* LOCAL FUNCTION DECLARATIONS ************************************************/

static void dlgEntryNumericError (GtkWidget* entry, double vmin, double vmax);
static gint dlgAnyVaList (GtkWidget* topWidget, GtkMessageType type,
                          GtkButtonsType buttons, const char* format,
                          va_list args);


/* LOCAL VARIABLE DEFINITIONS *************************************************/

static int sOutPrec = 6;        /* "cached" output precision (with default) */


/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** Error dialog for GTkEntry dialog elements.
 *
 *  \param entry        GtkEntry widget which has generated the error.
 *  \param vmin         Minimum allowed value (after applying \p multiplier).
 *  \param vmax         Maximum allowed value (after applying \p multiplier).
 *
 ******************************************************************************/
static void dlgEntryNumericError (GtkWidget* entry, double vmin, double vmax)
{
    GList* list;

    GtkWidget* topWidget = gtk_widget_get_toplevel (entry);

    gtk_widget_grab_focus (entry);

    /* Get list of mnemonic labels for GtkEntry
     */
    list = gtk_widget_list_mnemonic_labels (entry);
    ASSERT (g_list_first (list)->data != NULL);     /* required by GUI design */

    dlgError (topWidget,
              _("Input \"<b>%s</b>\" is invalid for <b>%s</b> (min. %G, max. %G)."),
              gtk_entry_get_text (GTK_ENTRY (entry)),
              gtk_label_get_label (GTK_LABEL (g_list_first (list)->data)),
              vmin, vmax);
    g_list_free (list);
} /* dlgEntryNumericError() */


/* FUNCTION *******************************************************************/
/** Base ask/warn/error dialog.
 *
 *  \param topWidget    Toplevel widget.
 *  \param type         GTK dialog type.
 *  \param buttons      GTK buttons to show/regard.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 *  \return             GTK response values from gtk_dialog_run(),
 *                      for example \c GTK_RESPONSE_YES.
 ******************************************************************************/
static gint dlgAnyVaList (GtkWidget* topWidget, GtkMessageType type,
                          GtkButtonsType buttons, const char* format,
                          va_list args)
{
    int ack;
    gchar *msg;
    GtkWidget *dialog;

    msg = g_strdup_vprintf (format, args);
    dialog = gtk_message_dialog_new_with_markup (
        GTK_WINDOW (topWidget), GTK_DIALOG_DESTROY_WITH_PARENT,
        type, buttons, NULL);
    gtk_message_dialog_set_markup (GTK_MESSAGE_DIALOG (dialog), msg);
    ack = gtk_dialog_run (GTK_DIALOG (dialog));
    gtk_widget_destroy (dialog);
    g_free (msg);

    return ack;
} /* dlgAnyVaList() */



/* EXPORTED FUNCTION DEFINITIONS **********************************************/


/* FUNCTION *******************************************************************/
/** Generic warning message dialog.
 *
 *  \param topWidget    Toplevel widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 ******************************************************************************/
void dlgWarn (GtkWidget* topWidget, const char* format, ...)
{
    va_list args;

    va_start (args, format);
    dlgAnyVaList (topWidget, GTK_MESSAGE_WARNING, GTK_BUTTONS_CLOSE, format,
                  args);
    va_end (args);
} /* dlgWarn() */



/* FUNCTION *******************************************************************/
/** Yes/No question dialog.
 *
 *  \param topWidget    Toplevel widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 *  \return             GTK response values from gtk_dialog_run(),
 *                      for example \c GTK_RESPONSE_YES.
 ******************************************************************************/
gint dlgAsk (GtkWidget* topWidget, const char* format, ...)
{
    va_list args;
    gint ack;

    va_start (args, format);
    ack = dlgAnyVaList (topWidget, GTK_MESSAGE_WARNING, GTK_BUTTONS_YES_NO,
                        format, args);
    va_end (args);

    return ack;
} /* dlgAsk() */



/* FUNCTION *******************************************************************/
/** Generic error message dialog.
 *
 *  \param topWidget    Toplevel widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 ******************************************************************************/
void dlgError (GtkWidget* topWidget, const char* format, ...)
{
    va_list args;

    va_start (args, format);
    dlgAnyVaList (topWidget, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, format,
                  args);
    va_end (args);
} /* dlgError() */


/* FUNCTION *******************************************************************/
/** File error message dialog.
 *
 *  \param topWidget    Toplevel widget.
 *  \param format       Printf like format string.
 *  \param filename     Filename in filesystem coding (must not be UTF-8), which
 *                      is used as first argument into the format string (needs
 *                      %s format coding).
 *  \param err          GLib error pointer.
 *
 ******************************************************************************/
void dlgErrorFile (GtkWidget* topWidget, char* format, char *filename, GError *err)
{
    GtkWidget *dialog;

    char *utf8name = g_filename_to_utf8 (filename, -1, NULL, NULL, NULL);

    if (utf8name == NULL)                 /* may be an UTF-8 conversion error */
    {
        utf8name = g_strdup (_("<i>Unknown</i>"));
    } /* if */

    dialog = gtk_message_dialog_new_with_markup (
        GTK_WINDOW (topWidget), GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, format, utf8name);

    if (err != NULL)
    {
        gtk_message_dialog_format_secondary_text (GTK_MESSAGE_DIALOG (dialog),
                                                  "%s", err->message);
    } /* if */

    gtk_dialog_run (GTK_DIALOG (dialog));
    gtk_widget_destroy (dialog);

    g_free (utf8name);
} /* dlgErrorFile() */



/* FUNCTION *******************************************************************/
/** Fetches a double value from a GtkEntry dialog widget.
 *
 *  \param topWidget    Toplevel widget.
 *  \param ename        Name of text entry widget (as set with GLADE_HOOKUP_OBJECT).
 *  \param vmin         Minimum allowed value (after applying \p multiplier).
 *  \param vmax         Maximum allowed value (after applying \p multiplier).
 *  \param multiplier   Multiplier for scaling the result (wrt. units).
 *  \param pResult      Pointer to result buffer.
 *
 *  \return             TRUE on success, else FALSE. If FALSE is returned then
 *                      a message was given to the user indicating the wrong
 *                      input.
 ******************************************************************************/
BOOL dlgGetDouble (GtkWidget* topWidget, const char *ename,
                   double vmin, double vmax, double multiplier, double *pResult)
{
    const char *str;
    char *tail;
    double result;

    GtkWidget *entry = lookup_widget (topWidget, ename);
    ASSERT (entry != NULL);

    str = gtk_entry_get_text (GTK_ENTRY (entry));
    errno = 0;
    result = g_strtod (str, &tail);

    if ((errno == 0) && (tail != str) && (*tail == '\0'))
    {
        result *= multiplier;

        if ((result >= vmin) && (result <= vmax))
        {
            *pResult = result;
            return TRUE;
        } /* if */
    } /* if */


    dlgEntryNumericError (entry, vmin / multiplier, vmax / multiplier);

    return FALSE;
} /* dlgGetDouble() */



/* FUNCTION *******************************************************************/
/** Fetches an integer value from a GtkEntry dialog widget.
 *
 *  \param topWidget    Toplevel widget.
 *  \param ename        Name of text entry widget (as set by GLADE_HOOKUP_OBJECT).
 *  \param vmin         Minimum allowed value.
 *  \param vmax         Maximum allowed value.
 *  \param pResult      Pointer to result buffer.
 *
 *  \return             TRUE on success, else FALSE. If FALSe is returned then
 *                      a message was given to the user indicating the wrong
 *                      input.
 ******************************************************************************/
BOOL dlgGetInt (GtkWidget* topWidget, const char *ename,
                int vmin, int vmax, int *pResult)
{
    const char *str;
    char *tail;
    long int result;

    GtkWidget *entry = lookup_widget (topWidget, ename);
    ASSERT (entry != NULL);

    str = gtk_entry_get_text (GTK_ENTRY (entry));
    errno = 0;
    result = strtol (str, &tail, 10);

    if ((errno == 0) && (tail != str) && (*tail == '\0'))
    {
        if ((result >= vmin) && (result <= vmax))
        {
            *pResult = result;
            return TRUE;
        } /* if */
    } /* if */


    dlgEntryNumericError (entry, vmin, vmax);

    return FALSE;
} /* dlgGetInt() */



/* FUNCTION *******************************************************************/
/** Sets a double value into a GtkEntry dialog widget.
 *
 *  \param topWidget    Toplevel widget.
 *  \param name         Name of text entry widget (as set by GLADE_HOOKUP_OBJECT).
 *  \param multiplier   Multiplier for scaling the result (wrt. units).
 *  \param value        The double value to set.
 *
 ******************************************************************************/
void dlgSetDouble (GtkWidget* topWidget, const char *name,
                   double multiplier, double value)
{
    char text[128];

    g_snprintf (text, sizeof(text), "%.*G", sOutPrec, value / multiplier);
    gtk_entry_set_text (GTK_ENTRY (lookup_widget (topWidget, name)), text);
} /* dlgSetDouble() */



/* FUNCTION *******************************************************************/
/**
 *  \brief Create a new dialog using \c gtk_dialog_new() with some adjustments.
 *
 *  \param topWidget    Top widget.
 *  \param title        Title of window.
 *
 *  \return             New \c GtkDialog widget.
 ******************************************************************************/
GtkWidget* dlgNewDialog (GtkWidget* topWidget, const char* title)
{
    GtkWidget *dialog = gtk_dialog_new ();

    gtk_window_set_transient_for (GTK_WINDOW (dialog), GTK_WINDOW (topWidget));
    gtk_window_set_destroy_with_parent (GTK_WINDOW (dialog), TRUE);
    gtk_window_set_title (GTK_WINDOW (dialog), title);
    gtk_window_set_type_hint (GTK_WINDOW (dialog), GDK_WINDOW_TYPE_HINT_DIALOG);
    gtk_window_set_resizable (GTK_WINDOW (dialog), FALSE);
    gtk_container_set_border_width (GTK_CONTAINER (dialog), GUI_DIALOG_BORDER_WIDTH);

    /* dialog area as a vertical GtkBox */
    gtk_box_set_spacing (
        GTK_BOX (gtk_dialog_get_content_area (GTK_DIALOG (dialog))),
        GUI_DIALOG_CHILD_VSPACING);

    return dialog;
} /* dlgNewDialog() */



/* FUNCTION *****************************************************************/
/**
 *  \brief Add action area buttons to dialog.
 *
 *  \param dialog       Dialog widget, created with gtk_dialog_new().
 *  \param grab         Response ID of button which shall be seen
 *                      as default widget on key \e Enter.
 *  \param num          Number of buttons (elements) in array \p btn.
 *  \param btn          Buttons to show.
 *
 ****************************************************************************/
void dlgAddActionButtons (GtkWidget* dialog, int grab,
                          int num, const DLG_ACTION_BTN *btn)
{
    int i;

    GtkWidget *vbox = gtk_dialog_get_content_area (GTK_DIALOG (dialog));

    /* draw a horizontal line with some extra margin at top */
    GtkWidget *spacer = gtk_separator_new (GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top (GTK_WIDGET (spacer), GUI_DIALOG_BORDER_WIDTH);
    gtk_box_pack_start (GTK_BOX (vbox), spacer, FALSE, FALSE, 0);

    for (i = 0; i < num; ++i, ++btn)
    {
        GtkWidget *widget = createImageButton (G_(btn->name), btn->img);
        gtk_dialog_add_action_widget (GTK_DIALOG (dialog), widget, btn->resp);
        gtk_widget_set_can_default (widget, TRUE);

        if (btn->resp == grab)
        {
            gtk_widget_grab_default (widget);
        } /* if */

        if (btn->resp == GTK_RESPONSE_HELP)
        {
            gtk_widget_set_sensitive (widget, PACKAGE_HELP_ENABLE);
        } /* if */
    } /* for */

} /* dlgAddActionButtons() */



/* FUNCTION *******************************************************************/
/** A little popup dialog, where the user shall enter a double value.
 *
 *  \param topWidget    Top widget.
 *  \param title        Title of window.
 *  \param label        Label to put before the GtkEntry text field.
 *  \param comment      An introduction displayed at top of the dialog (may be
 *                      NULL, then nothing is displayed at top position).
 *  \param pResult      Pointer to result buffer, which must be initialized with
 *                      a default value.
 *
 *  \return             TRUE on success, FALSE if the user has canceled.
 ******************************************************************************/
BOOL dlgPopupDouble (GtkWidget *topWidget, char *title, char *label,
                     char *comment, double *pResult)
{
    static const DLG_ACTION_BTN actions[] =
    {
        {GUI_BUTTON_LABEL_GTK_CANCEL, GUI_BUTTON_IMAGE_CANCEL, GTK_RESPONSE_CANCEL},
        {GUI_BUTTON_LABEL_GTK_OK, GUI_BUTTON_IMAGE_OK, GTK_RESPONSE_OK}
    };

    BOOL ret;
    char text[128];
    GtkWidget *widget, *entry, *hbox;

    GtkWidget *dialog = dlgNewDialog (topWidget, title);
    GtkWidget *vbox = gtk_dialog_get_content_area (GTK_DIALOG (dialog));

    /* comment text widget, a label */
    if (comment != NULL)
    {
        widget = gtk_label_new (comment);
        gtk_label_set_max_width_chars (GTK_LABEL (widget), 32);
        gtk_label_set_line_wrap (GTK_LABEL (widget), TRUE);
        gtk_label_set_use_markup (GTK_LABEL (widget), TRUE);
        gtk_box_pack_start (GTK_BOX (vbox), widget, FALSE, FALSE, 0);
    } /* if */

    /* horizontal box used for GtkEntry widget and associated GtkLabel */
    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, GUI_DIALOG_CHILD_HSPACING);
    gtk_box_pack_start (GTK_BOX (vbox), hbox, FALSE, FALSE, 0);

    /* add right-aligned label */
    widget = gtk_label_new_with_mnemonic (label);
    gtk_widget_set_halign (widget, GTK_ALIGN_END);
    gtk_box_pack_start (GTK_BOX (hbox), widget, FALSE, FALSE, 0);

    /* then add entry field (and it's value) */
    entry = gtk_entry_new ();
    gtk_box_pack_start (GTK_BOX (hbox), entry, FALSE, FALSE, 0);
    gtk_entry_set_width_chars (GTK_ENTRY (entry),
                               GUI_ENTRY_FLOAT_MAXWIDTH);
    gtk_entry_set_activates_default (GTK_ENTRY (entry), TRUE);
    g_snprintf (text, sizeof (text), "%.*G", sOutPrec, *pResult);
    gtk_entry_set_text (GTK_ENTRY (entry), text);
    gtk_label_set_mnemonic_widget (GTK_LABEL (widget), entry);
    GLADE_HOOKUP_OBJECT (dialog, entry, "dlgPopupEntry");

    /* action area (buttons), then show dialog */
    dlgAddActionButtons (dialog, GTK_RESPONSE_OK, N_ELEMENTS (actions), actions);
    gtk_widget_show_all (dialog);

    do
    {
        if (gtk_dialog_run (GTK_DIALOG (dialog)) == GTK_RESPONSE_CANCEL)
        {
            GLADE_HOOKUP_OBJECT_NO_REF (dialog, NULL, "dlgPopupEntry");
            gtk_widget_destroy (dialog);
            return FALSE;
        } /* if */

        ret = dlgGetDouble (dialog, "dlgPopupEntry", -DBL_MAX, DBL_MAX, 1.0,
                            pResult);
    } while (!ret);


    GLADE_HOOKUP_OBJECT_NO_REF (dialog, NULL, "dlgPopupEntry");
    gtk_widget_destroy (dialog);

    return ret;
} /* dlgPopupDouble() */



/* FUNCTION *******************************************************************/
/** Set general configuration option(s) for \e dialogSupport software module.
 *
 *  \param outPrec      output precision for double values (a'la \c printf)
 *
 ******************************************************************************/
void dlgSupportSetOptions (int outPrec)
{
    sOutPrec = outPrec;
} /* dlgSupportSetOptions() */
