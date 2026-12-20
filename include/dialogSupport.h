/**
 * \file        dialogSupport.h
 * \brief       Dialog helper functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef DLG_SUPPORT_H
#define DLG_SUPPORT_H


/* INCLUDE FILES ************************************************************/

#include "gui.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* GLOBAL MACRO DEFINITIONS *************************************************/


/* MACRO ********************************************************************/
/**
 *  \brief      Make a widget object reference string, to be used with macros
 *              HOOKUP_OBJREF() and HOOKUP_OBJFIND().
 *
 *  \param str  Raw string to be used for making the object reference.
 *
 *  \return     Object reference string.
 ****************************************************************************/
#define DLG_MAKE_OBJREF(str)    ("\x01" str)


/* MACRO ********************************************************************/
/**
 *  \brief      Checks for a valid object reference.
 *
 *  \param objref   String to be checked for validity as object reference.
 *
 *  \return     \c TRUE if \p objref is valid, else \c FALSE.
 ****************************************************************************/
#define DLG_IS_OBJREF(objref)   ((objref)[0] == '\x01')



/* GLOBAL TYPE DECLARATIONS *************************************************/


    /**
     * \brief   Action area button definition.
     */
    typedef struct
    {
        const char* name;   /**< button label name in GTK \e gettext domain */
        const char* img; /** button image name, e.g. "gtk-ok" or "gtk-help" */
        int resp;  /**< Response ID of this button, e.g. \c GTK_RESPONSE_OK */
    } DLG_ACTION_BTN;


    /**
     * \brief   Edit field attach descriptor.
     */
    typedef struct
    {
        int left;   /**< Horizontal start position in \c GtkGrid container. */
        int top;      /**< Vertical start position in \c GtkGrid container. */

        /**
         * Front label as a variant of \e Pango label text with mnemonic (un-
         * translated, \e gettext \c MSGID); or an object reference created
         * with macro #DLG_MAKE_OBJREF (in this case the label is only created
         * - no text).
         */
        const char* front;

        const char* tooltip;      /**< Tooltip associated with \c GtkEntry. */
        const char* objref;       /**< \c GtkEntry widget object reference. */
        BOOL hexpand; /**< Controls \c hexpand property of \c GtkEntry widget. */

        /**
         * Optional back label (typ. a unit) as a variant of \e Pango label
         * text (un-translated, \e gettext \c MSGID); or an object reference
         * created with macro #DLG_MAKE_OBJREF (in this case the label is only
         * created - no text).
         */
        const char* back;

        /* from here widget specific members start */

        int chwidth; /**< \c GtkEntry field width in number of chars (-1 for default) */

        int lower;                      /**< \c GtkSpinButton minimum value */
        int upper;                      /**< \c GtkSpinButton maximum value */

    } DLG_EDIT_ATTACH;


    /**
     * \brief   \c GtkComboBox attach descriptor.
     */
    typedef struct
    {
        int left;   /**< Horizontal start position in \c GtkGrid container. */
        int top;      /**< Vertical start position in \c GtkGrid container. */
        int width;     /**< \c GtkGrid cell width the \c GtkComboBox spans. */

        /**
         * \e Pango label text with mnemonic in front (un-translated,
         * \e gettext \c MSGID).
         */
        const char* front;

        const char* tooltip; /**< Tooltip associated with \c GtkComboBoxText. */
        const char* objref; /**< \c GtkComboBoxText widget object reference. */

        int num;            /** Number of text items in \c GtkComboBoxText. */
        const char* items[7];     /**< Strings (un-translated) in combobox. */

    } DLG_COMBO_ATTACH;


    /**
     * \brief   \c GtkCheckButton attach descriptor.
     */
    typedef struct
    {
        int left;   /**< Horizontal start position in \c GtkGrid container. */
        int top;      /**< Vertical start position in \c GtkGrid container. */
        int width;     /**< \c GtkGrid cell width the \c GtkCheckButton spans. */

        const char* name;             /**< Name/Label of \c GtkCheckButton. */
        const char* tooltip; /**< Tooltip associated with \c GtkCheckButton. */
        const char* objref; /**< \c GtkCheckButton widget object reference. */

    } DLG_CHKBTN_ATTACH;



/* EXPORTED FUNCTIONS *******************************************************/


/* FUNCTION *****************************************************************/
/** Fetches a double value from a \c GtkEntry dialog widget.
 *
 *  \param topWidget    Toplevel widget for \p objref lookup.
 *  \param objref       Object reference of edit field (as set by HOOKUP_OBJREF).
 *  \param vmin         Minimum allowed value (after applying \p multiplier).
 *  \param vmax         Maximum allowed value (after applying \p multiplier).
 *  \param multiplier   Multiplier for scaling the result (wrt. units).
 *  \param pResult      Pointer to result buffer.
 *
 *  \return             TRUE on success, else FALSE. If FALSe is returned then
 *                      a message was given to the user indicating the wrong
 *                      input.
 ****************************************************************************/
    BOOL dlgGetFloat (GtkWidget* topWidget, const char *objref,
                      double vmin, double vmax, double multiplier, double *pResult);


/* FUNCTION *******************************************************************/
/** Fetches an integer value from a \c GtkEntry dialog widget.
 *
 *  \param topWidget    Toplevel widget for \p objref lookup.
 *  \param objref       Object reference of edit field (as set by HOOKUP_OBJREF).
 *  \param vmin         Minimum allowed value.
 *  \param vmax         Maximum allowed value.
 *  \param pResult      Pointer to result buffer.
 *
 *  \return             TRUE on success, else FALSE. If FALSe is returned then
 *                      a message was given to the user indicating the wrong
 *                      input.
 ****************************************************************************/
    BOOL dlgGetInt (GtkWidget* topWidget, const char *objref,
                    int vmin, int vmax, int *pResult);


/* FUNCTION *******************************************************************/
/** Sets a double value into a \c GtkEntry edit field.
 *
 *  \param topWidget    Toplevel widget for \p objref lookup.
 *  \param objref       Object reference of edit field (as set by HOOKUP_OBJREF).
 *  \param multiplier   Multiplier for scaling the result (wrt. units).
 *  \param value        The double value to set.
 *
 ****************************************************************************/
    void dlgSetFloat (GtkWidget* topWidget, const char *objref,
                      double multiplier, double value);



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
GtkWidget* dlgNewLabel (const char* name, GtkAlign halign, GtkWidget* refWidget);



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
    GtkWidget* dlgNewFrame (const char* name, int border);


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
                                  const char* init, const DLG_EDIT_ATTACH* desc);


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
                                  int init, const DLG_EDIT_ATTACH* desc);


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
                                       BOOL init, const DLG_CHKBTN_ATTACH* desc);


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
                                   const DLG_COMBO_ATTACH* desc);


/* FUNCTION *****************************************************************/
/**
 *  \brief Creates a table widget, with some default properties.
 *
 *  \param[in]  border  Border width to set, if unequal to zero.
 *
 *  \return    Pointer to created \c GtkGrid widget.
 ****************************************************************************/
    GtkWidget* dlgNewTable (int border);


/* FUNCTION *****************************************************************/
/** \brief Create a \c GdkPixbuf from a pixmap file.
 *
 *  \param[in]  filename        Pixmap filename.
 *
 *  \return    A newly allocated \c GdkPixbuf, representing the pixmap file.
 ****************************************************************************/
    GdkPixbuf* dlgNewPixbufFromFile (const char* filename);


/* FUNCTION *****************************************************************/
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
 ****************************************************************************/
    GtkWidget* dlgNewImageMenuItem (const char* name, const char* img,
                                    GtkAccelGroup* accel_group, guint accel_key);


/* FUNCTION *****************************************************************/
/** \brief Creates a \c GtkButton containing an image/label from stock.
 *  \note  Replacement for gtk_button_new_from_stock() which is deprecated
 *         since GTK 3.10.
 *
 *  \param[in]  name    Label to be applied (translated by \e gettext).
 *  \param[in]  img     Icon image (file) name.
 *
 *  \return    Pointer to created \c GtkButton widget.
 ****************************************************************************/
    GtkWidget* dlgNewImageButton (const char* name, const char* img);


/* FUNCTION *****************************************************************/
/**
 *  \brief Create a new dialog using \c gtk_dialog_new() with some adjustments.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param title        Title of window.
 *
 *  \return             New \c GtkDialog widget.
 ****************************************************************************/
    GtkWidget* dlgNewDialog (GtkWidget* parent, const char* title);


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
                              int num, const DLG_ACTION_BTN *btn);


/* FUNCTION *****************************************************************/
/** Set general configuration option(s) for \e dialogSupport software module.
 *
 *  \param outPrec      output precision for double values (a'la \c printf)
 *
 ****************************************************************************/
    void dlgSupportSetOptions (int outPrec);



#ifdef  __cplusplus
}
#endif


#endif /* DLG_SUPPORT_H */
