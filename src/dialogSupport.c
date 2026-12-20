/**
 * \file        dialogSupport.c
 * \brief       Dialog helper functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES **************************************************************/

#include "support.h"  /* getPackageDirectory() */
#include "dialogSupport.h"
#include "msgBox.h"
#include "cfgSettings.h"

#include <string.h> /* strchr() */
#include <stdlib.h>
#include <errno.h>


/* LOCAL FUNCTION DECLARATIONS ************************************************/

static void dlgThrowNumberErr (GtkWidget* entry, double vmin, double vmax);
static void attachEntryOnTable (GtkWidget* topWidget, GtkWidget* table,
                                GtkWidget* entry, const DLG_EDIT_ATTACH* desc);


/* LOCAL VARIABLE DEFINITIONS *************************************************/

static int sOutPrec = 6;        /* "cached" output precision (with default) */


/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** Error message box for float/integer conversion errors.
 *
 *  \param entry        GtkEntry widget which has generated the error.
 *  \param vmin         Minimum allowed value (after applying \p multiplier).
 *  \param vmax         Maximum allowed value (after applying \p multiplier).
 *
 ******************************************************************************/
static void dlgThrowNumberErr (GtkWidget* entry, double vmin, double vmax)
{
    GList* list;

    gtk_widget_grab_focus (entry);

    /* Get list of mnemonic labels for GtkEntry
     */
    list = gtk_widget_list_mnemonic_labels (entry);
    ASSERT (g_list_first (list)->data != NULL);     /* required by GUI design */

    msgBoxError (
        gtk_widget_get_toplevel (entry),
        _("Input \"<b>%s</b>\" is invalid for <b>%s</b> (min. %G, max. %G)."),
        gtk_entry_get_text (GTK_ENTRY (entry)),
        gtk_label_get_label (GTK_LABEL (g_list_first (list)->data)),
        vmin, vmax);

    g_list_free (list);
} /* dlgThrowNumberErr() */



/* FUNCTION *******************************************************************/
/**
 *  \brief  Create the front and (optional) back label associated with a
 *          \c GtkEntry edit field, using a descriptor, and attach to a table.
 *
 *  \param  topWidget   Toplevel widget for object reference assignment.
 *  \param  table       The table (\c GtkGrid) all dialog items must be attached.
 *  \param  entry       The edit field (\c GtkEntry) to attach.
 *  \param  desc        Descriptor for edit field and front/back labels.
 *
 ******************************************************************************/
static void attachEntryOnTable (GtkWidget* topWidget, GtkWidget* table,
                                GtkWidget* entry, const DLG_EDIT_ATTACH* desc)
{
    GtkWidget *label;

    HOOKUP_OBJREF (topWidget, entry, desc->objref);

    gtk_entry_set_activates_default (GTK_ENTRY (entry), TRUE);
    gtk_widget_set_tooltip_text (entry, gettext (desc->tooltip));
    gtk_widget_set_halign (entry, GTK_ALIGN_FILL);
    gtk_widget_set_hexpand (entry, desc->hexpand);

    if (DLG_IS_OBJREF (desc->front))
    {
        label = dlgNewLabel (NULL, GTK_ALIGN_END, entry);
        HOOKUP_OBJREF (topWidget, label, desc->front);
    } /* if */
    else
    {
        label = dlgNewLabel (gettext (desc->front), GTK_ALIGN_END, entry);
    } /* else */

    gtk_grid_attach (GTK_GRID (table), label, desc->left, desc->top, 1, 1);
    gtk_grid_attach (GTK_GRID (table), entry, desc->left + 1, desc->top, 1, 1);

    if (desc->back != NULL)
    {
        if (DLG_IS_OBJREF (desc->back))
        {
            label = dlgNewLabel (NULL, GTK_ALIGN_START, NULL);
            HOOKUP_OBJREF (topWidget, label, desc->back);
        } /* if */
        else
        {
            label = dlgNewLabel (gettext (desc->back), GTK_ALIGN_START, NULL);
        } /* else */

        gtk_grid_attach (GTK_GRID (table), label, desc->left + 2, desc->top, 1, 1);
    } /* if */

} /* dlgNewEditOnTable() */



/* EXPORTED FUNCTION DEFINITIONS **********************************************/


/* FUNCTION *******************************************************************/
/** Fetches a double value from a \c GtkEntry dialog widget.
 *
 *  \param topWidget    Toplevel widget for \p objref lookup.
 *  \param objref       Object reference of edit field (as set by HOOKUP_OBJREF).
 *  \param vmin         Minimum allowed value (after applying \p multiplier).
 *  \param vmax         Maximum allowed value (after applying \p multiplier).
 *  \param multiplier   Multiplier for scaling the result (wrt. units).
 *  \param pResult      Pointer to result buffer.
 *
 *  \return             TRUE on success, else FALSE. If FALSE is returned then
 *                      a message was given to the user indicating the wrong
 *                      input.
 ******************************************************************************/
BOOL dlgGetFloat (GtkWidget* topWidget, const char *objref,
                  double vmin, double vmax, double multiplier, double *pResult)
{
    const char *str;
    char *tail;
    double result;

    GtkWidget *entry = HOOKUP_OBJFIND (topWidget, objref);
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


    dlgThrowNumberErr (entry, vmin / multiplier, vmax / multiplier);

    return FALSE;
} /* dlgGetFloat() */



/* FUNCTION *******************************************************************/
/** Fetches an integer value from a \c GtkEntry dialog widget.
 *
 *  \param topWidget    Toplevel widget for \p objref lookup.
 *  \param objref       Object reference of edit field (as set by HOOKUP_OBJREF).
 *  \param vmin         Minimum allowed value.
 *  \param vmax         Maximum allowed value.
 *  \param pResult      Pointer to result buffer.
 *
 *  \return             TRUE on success, else FALSE. If FALSE is returned then
 *                      a message was given to the user indicating the wrong
 *                      input.
 ******************************************************************************/
BOOL dlgGetInt (GtkWidget* topWidget, const char *objref,
                int vmin, int vmax, int *pResult)
{
    const char *str;
    char *tail;
    long int result;

    GtkWidget *entry = HOOKUP_OBJFIND (topWidget, objref);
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


    dlgThrowNumberErr (entry, vmin, vmax);

    return FALSE;
} /* dlgGetInt() */



/* FUNCTION *******************************************************************/
/** Sets a double value into a \c GtkEntry edit field.
 *
 *  \param topWidget    Toplevel widget for \p objref lookup.
 *  \param objref       Object reference of edit field (as set by HOOKUP_OBJREF).
 *  \param multiplier   Multiplier for scaling the result (wrt. units).
 *  \param value        The double value to set.
 *
 ******************************************************************************/
void dlgSetFloat (GtkWidget* topWidget, const char *objref,
                  double multiplier, double value)
{
    char text[128];

    g_snprintf (text, sizeof(text), "%.*G", sOutPrec, value / multiplier);
    gtk_entry_set_text (GTK_ENTRY (HOOKUP_OBJFIND (topWidget, objref)), text);
} /* dlgSetFloat() */




/* FUNCTION *******************************************************************/
/**
 *  \brief Create a new \c GtkLabel with \e Pango markup, (optional) mnemonic
 *         handling and horizontal alignment.
 *
 *  \param name         Name string.
 *  \param halign       Horizontal alignment (GTK default is \c GTK_ALIGN_FILL).
 *  \param refWidget    Referenced mnemonic widget (may be \c NULL).
 *
 *  \return             New \c GtkLabel widget.
 ******************************************************************************/
GtkWidget* dlgNewLabel (const char* name, GtkAlign halign, GtkWidget* refWidget)
{
    GtkWidget* label;

    if ((name == NULL) || (strchr (name, '_') == NULL))
    {
        label = gtk_label_new (name);
    } /* if */
    else
    {
        label = gtk_label_new_with_mnemonic (name);
    } /* else */

    gtk_widget_set_halign (label, halign);
    gtk_label_set_use_markup (GTK_LABEL (label), TRUE);

#if GTK_CHECK_VERSION(3, 16, 0)
    switch (halign)
    {
        case GTK_ALIGN_END:
            gtk_label_set_xalign (GTK_LABEL (label), 1.0);
            break;
        case GTK_ALIGN_START:
            gtk_label_set_xalign (GTK_LABEL (label), 0.0);
            break;
        default:
            break;
    } /* switch */
#endif

    if (refWidget != NULL)
    {
        gtk_label_set_mnemonic_widget (GTK_LABEL (label), refWidget);
    } /* if */

    return label;
} /* dlgNewLabel() */



/* FUNCTION *******************************************************************/
/**
 *  \brief Create a new dialog using \c gtk_dialog_new() with some adjustments.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param title        Title of window.
 *
 *  \return             New \c GtkDialog widget.
 ******************************************************************************/
GtkWidget* dlgNewDialog (GtkWidget* parent, const char* title)
{
    GtkWidget *dialog = gtk_dialog_new ();

    gtk_window_set_transient_for (GTK_WINDOW (dialog), GTK_WINDOW (parent));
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



/* FUNCTION *******************************************************************/
/**
 *  \brief  Creates a \c GtkFrame widget, with some default properties.
 *
 *  \param  name    Title of frame (translated, \e gettext \c MSGSTR).
 *  \param  border  Border width to set, if unequal to zero.  If negative
 *                  then the frame rectangle is not painted.
 *
 *  \return Pointer to created \c GtkFrame widget.
 ******************************************************************************/
GtkWidget* dlgNewFrame (const char* name, int border)
{
    GtkWidget* frame = gtk_frame_new (NULL);
    GtkWidget* label = gtk_label_new (name);

    gtk_label_set_use_markup (GTK_LABEL (label), TRUE);
    gtk_frame_set_label_widget (GTK_FRAME (frame), label);

    if (border < 0)
    {
        gtk_frame_set_shadow_type (GTK_FRAME (frame), GTK_SHADOW_NONE);
    } /* if */
    else
    {
        if (border > 0)
        {
            gtk_container_set_border_width (GTK_CONTAINER (frame), border);
        } /* if */
    } /* else */

    return frame;
} /* dlgNewFrame() */



/* FUNCTION *******************************************************************/
/**
 *  \brief Creates a table widget, with some default properties.
 *
 *  \param  border  Border width to set, if unequal to zero.
 *
 *  \return Pointer to created \c GtkGrid widget.
 ******************************************************************************/
GtkWidget* dlgNewTable (int border)
{
    GtkWidget* table = gtk_grid_new ();

    gtk_grid_set_row_spacing (GTK_GRID (table), GUI_DIALOG_CHILD_VSPACING);
    gtk_grid_set_column_spacing (GTK_GRID (table), GUI_DIALOG_CHILD_HSPACING);
    gtk_widget_set_hexpand (table, FALSE);

    if (border > 0)
    {
        gtk_container_set_border_width (GTK_CONTAINER (table), border);
    } /* if */

    return table;
} /* dlgNewTable() */



/* FUNCTION *******************************************************************/
/**
 *  \brief  Create a \c GtkEntry edit field together with it's associated
 *          front and (optional) back labels, using a descriptor, and attach
 *          to a table.
 *
 *  \param  topWidget   Toplevel widget for object reference assignment.
 *  \param  table       The table (\c GtkGrid) all dialog items must be attached.
 *  \param  init        Initial text value of edit field.
 *  \param  desc        Descriptor for edit field and front/back labels.
 *
 *  \return Pointer to created \c GtkEntry widget.
 ******************************************************************************/
GtkWidget* dlgNewEditOnTable (GtkWidget* topWidget, GtkWidget* table,
                              const char* init, const DLG_EDIT_ATTACH* desc)
{
    GtkWidget *entry = gtk_entry_new ();

    gtk_entry_set_width_chars (GTK_ENTRY (entry), desc->chwidth);
    gtk_entry_set_text (GTK_ENTRY (entry), init);
    attachEntryOnTable (topWidget, table, entry, desc);

    return entry;
} /* dlgNewEditOnTable() */



/* FUNCTION *******************************************************************/
/**
 *  \brief  Create a \c GtkSpinButton together with it's associated front and
 *          (optional) back labels, using a descriptor, and attach to a table.
 *  \note   A \c GtkSpinButton is a derived object from \c GtkEntry.
 *  \param  topWidget   Toplevel widget for object reference assignment.
 *  \param  table       The table (\c GtkGrid) all dialog items must be attached.
 *  \param  init        Initial text value of spin button edit field.
 *  \param  desc        Descriptor for spin button and front/back labels.
 *
 *  \return Pointer to created \c GtkSpinButton widget.
 ******************************************************************************/
GtkWidget* dlgNewSpinOnTable (GtkWidget* topWidget, GtkWidget* table,
                              int init, const DLG_EDIT_ATTACH* desc)
{
    GtkAdjustment *adjust =
        gtk_adjustment_new (init, desc->lower, desc->upper, 1, 10, 0);
    GtkWidget *spin = gtk_spin_button_new (adjust, 1, 0);

    gtk_spin_button_set_numeric (GTK_SPIN_BUTTON (spin), TRUE);
    attachEntryOnTable (topWidget, table, spin, desc);

    return spin;
} /* dlgNewSpinOnTable() */



/* FUNCTION *******************************************************************/
/**
 *  \brief  Create a \c GtkCheckButton, using a descriptor, and attach
 *          to a table.
 *
 *  \param  topWidget   Toplevel widget for object reference assignment.
 *  \param  table       Table (\c GtkGrid) the check button has to be attached.
 *  \param  init        Initial value of check button.
 *  \param  desc        Descriptor for check button.
 *
 *  \return Pointer to created \c GtkCheckButton widget.
 ******************************************************************************/
GtkWidget* dlgNewChkButtonOnTable (GtkWidget* topWidget, GtkWidget* table,
                                   BOOL init, const DLG_CHKBTN_ATTACH* desc)
{
    GtkWidget *chkbtn;

    if (strchr (desc->name, '_') == NULL)
    {
        chkbtn = gtk_check_button_new_with_label (gettext (desc->name));
    } /* if */
    else
    {
        chkbtn = gtk_check_button_new_with_mnemonic (gettext (desc->name));
    } /* else */

    gtk_widget_set_tooltip_text (chkbtn, gettext (desc->tooltip));
    gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (chkbtn), init);
    gtk_grid_attach (GTK_GRID (table), chkbtn,
                     desc->left, desc->top, desc->width, 1);
    HOOKUP_OBJREF (topWidget, chkbtn, desc->objref);

    return chkbtn;
} /* dlgNewChkButtonOnTable() */



/* FUNCTION *******************************************************************/
/**
 *  \brief  Create a \c GtkComboBox with a (optional) front label and some
 *          text items inside, using a descriptor, and attach to a table.
 *
 *  \param  topWidget   Toplevel widget for object reference assignment.
 *  \param  table       The table (\c GtkGrid) all dialog items must be attached.
 *  \param  desc        Descriptor for combobox, contained items and label.
 *
 *  \return Pointer to created \c GtkComboBoxText widget.
 ******************************************************************************/
GtkWidget* dlgNewComboOnTable (GtkWidget* topWidget, GtkWidget* table,
                               const DLG_COMBO_ATTACH* desc)
{
    int i;
    GtkWidget *label, *combo;
    gboolean withLabel = (desc->front != NULL);

    GtkWidget* ebox = gtk_event_box_new ();
    gtk_widget_set_tooltip_text (ebox, gettext (desc->tooltip));
    gtk_grid_attach (GTK_GRID (table), ebox,
                     withLabel ? (desc->left + 1) : desc->left,
                     desc->top, desc->width, 1);

    combo = gtk_combo_box_text_new ();
    gtk_container_add (GTK_CONTAINER (ebox), combo);
    HOOKUP_OBJREF (topWidget, combo, desc->objref);

    for (i = 0; i < desc->num; ++i)
    {
        gtk_combo_box_text_append_text (
            GTK_COMBO_BOX_TEXT (combo), gettext (desc->items[i]));
    } /* for */

    if (withLabel)
    {
        label = dlgNewLabel (gettext (desc->front), GTK_ALIGN_END, combo);
        gtk_grid_attach (GTK_GRID (table), label, desc->left, desc->top, 1, 1);
    } /* if */

    return combo;

} /* dlgNewComboOnTable() */



/* FUNCTION *******************************************************************/
/** \brief Create a \c GdkPixbuf from a pixmap file.
 *
 *  \param[in]  filename        Pixmap filename.
 *
 *  \return    A newly allocated \c GdkPixbuf, representing the pixmap file.
 ******************************************************************************/
GdkPixbuf* dlgNewPixbufFromFile (const char* filename)
{
    char *path;
    char *subdir;
    GdkPixbuf *pixbuf;
    GError *error = NULL;

    ASSERT (filename != NULL);

    subdir = getPackageDirectory (DIR_ID_PIXMAPS);
    path = g_build_filename (subdir, filename, NULL);

    if (path == NULL)
    {
        g_free (subdir);
        g_warning (_("Couldn't find pixmap file '%s'"), filename);

        return NULL;
    } /* if */

    pixbuf = gdk_pixbuf_new_from_file (path, &error);

    if (pixbuf == NULL)
    {
        g_warning (_("Failed to create pixbuf from file '%s': %s"),
                   path, error->message);
        g_error_free (error);
    } /* if */

    g_free (path);
    g_free (subdir);

    return pixbuf;
} /* dlgNewPixbufFromFile() */


/* FUNCTION *******************************************************************/
/** \brief Creates a \c GtkMenuItem containing an image/label from stock.
 *  \note  Replacement for gtk_image_menu_item_new_from_stock() which is
 *         deprecated since GTK 3.10.
 *
 *  \param[in]  name    Label to be applied (translated by \e gettext).
 *  \param[in]  img     Icon image (file) name.
 *  \param[in,out] accel_group   The accelerator group.
 *  \param[in]  accel_key   The accelerator key, or \c GDK_KEY_VoidSymbol
 *                          in case there is none.
 *
 *  \return    Pointer to created \c GtkMenuItem widget.
 ******************************************************************************/
GtkWidget* dlgNewImageMenuItem (const char* name, const char* img,
                                GtkAccelGroup* accel_group, guint accel_key)
{
    GtkWidget *item = gtk_menu_item_new ();
    GtkWidget *label = gtk_accel_label_new (name);
    GtkWidget *icon = gtk_image_new_from_icon_name (img, GTK_ICON_SIZE_MENU);
    GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL,
                                  GUI_DIALOG_CHILD_HSPACING);

    gtk_container_add (GTK_CONTAINER (box), icon);
    gtk_label_set_use_underline (GTK_LABEL (label), TRUE);
#if GTK_CHECK_VERSION(3, 16, 0)
    gtk_label_set_xalign (GTK_LABEL (label), 0.0);
#endif

    if (accel_key != GDK_KEY_VoidSymbol)
    {
        gtk_widget_add_accelerator (item, "activate", accel_group,
                                    accel_key, GDK_CONTROL_MASK, GTK_ACCEL_VISIBLE);
    } /* if */

    gtk_accel_label_set_accel_widget (GTK_ACCEL_LABEL (label), item);
    gtk_box_pack_end (GTK_BOX (box), label, TRUE, TRUE, 0);
    gtk_container_add (GTK_CONTAINER (item), box);
    gtk_widget_show_all (item);

    return item;
} /* dlgNewImageMenuItem() */



/* FUNCTION *******************************************************************/
/** \brief Creates a \c GtkButton containing an image/label from stock.
 *  \note  Replacement for gtk_button_new_from_stock() which is deprecated
 *         since GTK 3.10.
 *
 *  \param[in]  name    Label to be applied (translated by \e gettext).
 *  \param[in]  img     Icon image (file) name.
 *
 *  \return    Pointer to created \c GtkButton widget.
 ******************************************************************************/
GtkWidget* dlgNewImageButton (const char* name, const char* img)
{
    GtkWidget *widget = gtk_button_new_from_icon_name (img, GTK_ICON_SIZE_BUTTON);

    gtk_button_set_label (GTK_BUTTON (widget), name);
    gtk_button_set_use_underline (GTK_BUTTON (widget), TRUE);

#if GTK_CHECK_VERSION(3, 10, 0)     /* else button images not shown anymore */
    gtk_button_set_always_show_image (GTK_BUTTON (widget), TRUE);
#endif

    return widget;
} /* dlgNewImageButton() */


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
        GtkWidget *widget = dlgNewImageButton (G_(btn->name), btn->img);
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
/** Set general configuration option(s) for \e dialogSupport software module.
 *
 *  \param outPrec      output precision for double values (a'la \c printf)
 *
 ******************************************************************************/
void dlgSupportSetOptions (int outPrec)
{
    sOutPrec = outPrec;
} /* dlgSupportSetOptions() */
