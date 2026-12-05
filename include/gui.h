/**
 * \file        gui.h
 * \brief       GUI header files.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef GUI_H
#define GUI_H


#include "base.h"   /* includes config.h (include before GNU system headers) */
#include "support.h"           /* gettext macros and file handling functions */

#include <gtk/gtk.h>


#ifdef  __cplusplus
extern "C" {
#endif


#if (GTK_MAJOR_VERSION == 3)
#define GUI_GTK_GETTEXT_DOMAIN  "gtk30"       /**< \e gettext domain of GTK */
#else
#error "Adopt GUI_GTK_GETTEXT_DOMAIN to GTK version!"
#endif


 /**
  * \brief      Width (in chars) of a \c GtkEntry for float numbers.
  * \attention  This value must be less than #GUI_ENTRY_FLOAT_MAXWIDTH.
  */
#define GUI_ENTRY_FLOAT_WIDTH       10


 /**
  * \brief      Maximum width (in chars) of a \c GtkEntry for float values.
  */
#define GUI_ENTRY_FLOAT_MAXWIDTH    (DBL_DIG + 5)


/**
 * \brief       Border width (in pixel) of a \c GtkFrame, \c GtkGrid, \c GtkDialog
 *              or any grouping widget, sometimes also big labels/entries.
 */
#define GUI_DIALOG_BORDER_WIDTH     10


/**
 * \brief       Vertical child spacing, for example within \c GtkBox or
 *              between \c GtkGrid cells, typ. "lines" of dialog elements.
 */
#define GUI_DIALOG_CHILD_VSPACING   6


/**
 * \brief       Horizontal child spacing, e.g. between a \c GtkLabel and the
 *              associated  \c GtkEntry field or between \c GtkGrid cells.
 */
#define GUI_DIALOG_CHILD_HSPACING   8


/**
 * \brief       Translate string from GTK \e gettext domain to current language.
 * \param[in]   str     String to translate.
 * \return      Translated string.
 */
#define G_(str) dgettext (GUI_GTK_GETTEXT_DOMAIN, (str))



/** @defgroup gui_icons Icons
 *
 *  \note   All images/icons named \"gtk-*\" are deprecated since GTK 3.10
 *          and should be replaced by icon names from freedektop.org
 *          \e Icon \e Naming \e Specification.  OK/Cancel/Apply buttons
 *          should not use images anymore (i ignored this for the moment).
 *          Unfortunately some images like \"document-save.png\" are not
 *          available in all sizes and in most themes (today). So i decided
 *          (for the moment) to leave some as they were in the past.
 *  @{
 */

#define GUI_CURSOR_IMAGE_CROSS          "cross"
#define GUI_CURSOR_IMAGE_WATCH          "watch"

#define GUI_ICON_IMAGE_PREFS            "preferences-other"

#define GUI_BUTTON_IMAGE_OK             "gtk-ok"
#define GUI_BUTTON_IMAGE_CANCEL         "gtk-cancel"
#define GUI_BUTTON_IMAGE_APPLY          "gtk-apply"
#define GUI_BUTTON_IMAGE_HELP           "gtk-help"
#define GUI_BUTTON_IMAGE_PRINT          "document-print"
#define GUI_BUTTON_IMAGE_OPEN           "gtk-open"
#define GUI_BUTTON_IMAGE_SAVE           "gtk-save"
#define GUI_BUTTON_IMAGE_PREFS          GUI_ICON_IMAGE_PREFS
#define GUI_BUTTON_IMAGE_COEFF_EDIT     "gtk-edit"
#define GUI_BUTTON_IMAGE_COEFF_MULTIPLY "view-fullscreen"
#define GUI_BUTTON_IMAGE_COEFF_ROUND    "gtk-convert"


#define GUI_MENU_IMAGE_HELP             "help-contents"
#define GUI_MENU_IMAGE_ABOUT            "help-about"
#define GUI_MENU_IMAGE_INFO             "document-properties"
#define GUI_MENU_IMAGE_PRINT            "document-print"
#define GUI_MENU_IMAGE_OPEN             "document-open"
#define GUI_MENU_IMAGE_SAVE             "document-save"
#define GUI_MENU_IMAGE_SAVE_AS          "document-save-as"
#define GUI_MENU_IMAGE_NEW              "document-new"
#define GUI_MENU_IMAGE_EXPORT           "document-export" /* not available in Adwaita */
#define GUI_MENU_IMAGE_PREFS            GUI_ICON_IMAGE_PREFS
#define GUI_MENU_IMAGE_QUIT             "application-exit"

/** @} */


/** @defgroup gui_labels Re-used Labels
 *
 *  @{
 */
#define GUI_BUTTON_LABEL_GTK_OK         "_OK" /* LC_ALL name in GTK \e gettext domain */
#define GUI_BUTTON_LABEL_GTK_CANCEL     "_Cancel"
#define GUI_BUTTON_LABEL_GTK_APPLY      "_Apply"
#define GUI_BUTTON_LABEL_GTK_HELP       "_Help"
#define GUI_BUTTON_LABEL_GTK_PRINT      "_Print"

#define GUI_BUTTON_LABEL_OK             G_(GUI_BUTTON_LABEL_GTK_OK)
#define GUI_BUTTON_LABEL_CANCEL         G_(GUI_BUTTON_LABEL_GTK_CANCEL)
#define GUI_BUTTON_LABEL_APPLY          G_(GUI_BUTTON_LABEL_GTK_APPLY)
#define GUI_BUTTON_LABEL_HELP           G_(GUI_BUTTON_LABEL_GTK_HELP)
#define GUI_BUTTON_LABEL_PRINT          G_(GUI_BUTTON_LABEL_GTK_PRINT)

#define GUI_BUTTON_LABEL_SETTINGS       _("Settings")

#define GUI_MENU_LABEL_HELP             G_("_Help")
#define GUI_MENU_LABEL_MANUAL           _("Manual")
#define GUI_MENU_LABEL_ABOUT            G_("About")
#define GUI_MENU_LABEL_PRINT            GUI_BUTTON_LABEL_PRINT
#define GUI_MENU_LABEL_OPEN             G_("_Open")
#define GUI_MENU_LABEL_SAVE             G_("_Save")
#define GUI_MENU_LABEL_SAVE_AS          _("Save _As")
#define GUI_MENU_LABEL_NEW              _("_New")
#define GUI_MENU_LABEL_EXPORT           _("_Export")
#define GUI_MENU_LABEL_SETTINGS         GUI_BUTTON_LABEL_SETTINGS
#define GUI_MENU_LABEL_INFO             _("Project Info")
#define GUI_MENU_LABEL_QUIT             _("_Quit")

/** @} */


/** @defgroup gui_help Help URIs
 *
 *  @{
 */
#define GUI_HELP_URI_MANUAL             "help:" PACKAGE
#define GUI_HELP_URI_DESIGN_UNDEF       GUI_HELP_URI_MANUAL "/dialog-synthesis"
#define GUI_HELP_URI_DESIGN_LINFIR      GUI_HELP_URI_MANUAL "/dialog-linfir"
#define GUI_HELP_URI_DESIGN_STDIIR      GUI_HELP_URI_MANUAL "/dialog-stdiir"
#define GUI_HELP_URI_DESIGN_MISC        GUI_HELP_URI_MANUAL "/dialog-miscsys"
#define GUI_HELP_URI_APP_SETTINGS       GUI_HELP_URI_MANUAL "/dialog-settings"
#define GUI_HELP_URI_PLOT_SETTINGS      GUI_HELP_URI_MANUAL "/dialog-plot"
#define GUI_HELP_URI_PRJ_INFO           GUI_HELP_URI_MANUAL "/dialog-prjinfo"

/** @} */


#ifdef  __cplusplus
}
#endif


#endif /* GUI_H */
