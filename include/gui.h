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
#include <float.h>  /* DBL_DIG */


#ifdef  __cplusplus
extern "C" {
#endif


#if (GTK_MAJOR_VERSION == 3)
/**
 * \brief       \e gettext domain of GTK.
 * \note        Use the following (example) command to see all message strings in \e gettext database:
 *              \code{.bash}
 *              msgunfmt /usr/share/locale/de/LC_MESSAGES/gtk30.mo > gtk30.po
 *              \endcode
 */
#define GUI_GTK_GETTEXT_DOMAIN  "gtk30"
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
#define G_(str)     dgettext (GUI_GTK_GETTEXT_DOMAIN, (str))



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
#define GUI_BUTTON_IMAGE_CLOSE          "gtk-close"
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
#define GUI_MENU_IMAGE_SAVEAS           "document-save-as"
#define GUI_MENU_IMAGE_NEW              "document-new"
#define GUI_MENU_IMAGE_EXPORT           "document-export" /* not available in Adwaita */
#define GUI_MENU_IMAGE_PREFS            GUI_ICON_IMAGE_PREFS
#define GUI_MENU_IMAGE_QUIT             "application-exit"

/** @} */


/** @defgroup   gui_labels Re-used Labels
 *
 *  @note       Defines with suffix \c MSGID are un-translated \e gettext
 *              strings (\c LC_ALL=C).  Defines with suffix \c MSGSTR are
 *^             translated strings, associated with a \e gettext domain and
 *              for a particular language.
 *  @{
 */
#define GUI_BUTTON_LABEL_OK_MSGID       "_OK"
#define GUI_BUTTON_LABEL_OK_MSGSTR      G_("_OK")

#define GUI_BUTTON_LABEL_CANCEL_MSGID   "_Cancel"
#define GUI_BUTTON_LABEL_CANCEL_MSGSTR  G_("_Cancel")

#define GUI_BUTTON_LABEL_APPLY_MSGID    "_Apply"
#define GUI_BUTTON_LABEL_APPLY_MSGSTR   G_("_Apply")

#define GUI_BUTTON_LABEL_CLOSE_MSGID    "_Close"
#define GUI_BUTTON_LABEL_CLOSE_MSGSTR   G_("_Close")

#define GUI_BUTTON_LABEL_HELP_MSGID     "_Help"
#define GUI_BUTTON_LABEL_HELP_MSGSTR    G_("_Help")

#define GUI_BUTTON_LABEL_PRINT_MSGID    "_Print"
#define GUI_BUTTON_LABEL_PRINT_MSGSTR   G_("_Print")

#define GUI_BUTTON_LABEL_PREFS_MSGSTR   G_("_Preferences")


#define GUI_MENU_LABEL_HELP_DOMAIN      GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_HELP_MSGID       "_Help"
#define GUI_MENU_LABEL_HELP_MSGSTR      G_("_Help")

#define GUI_MENU_LABEL_MANUAL_DOMAIN    GETTEXT_PACKAGE
#define GUI_MENU_LABEL_MANUAL_MSGID     "Manual"
#define GUI_MENU_LABEL_MANUAL_MSGSTR    _("Manual")

#define GUI_MENU_LABEL_ABOUT_DOMAIN     GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_ABOUT_MSGID      "About"
#define GUI_MENU_LABEL_ABOUT_MSGSTR     G_("About")

#define GUI_MENU_LABEL_PRINT_DOMAIN     GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_PRINT_MSGID      "_Print"
#define GUI_MENU_LABEL_PRINT_MSGSTR     G_("_Print")

#define GUI_MENU_LABEL_OPEN_DOMAIN      GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_OPEN_MSGID       "_Open"
#define GUI_MENU_LABEL_OPEN_MSGSTR      G_("_Open")

#define GUI_MENU_LABEL_SAVE_DOMAIN      GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_SAVE_MSGID       "_Save"
#define GUI_MENU_LABEL_SAVE_MSGSTR      G_("_Save")

#define GUI_MENU_LABEL_NEW_DOMAIN       GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_NEW_MSGID        "_New"
#define GUI_MENU_LABEL_NEW_MSGSTR       G_("_New")


#define GUI_MENU_LABEL_SAVEAS_DOMAIN    GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_SAVEAS_MSGID     "Save _As"
#define GUI_MENU_LABEL_SAVEAS_MSGSTR    G_("Save _As")

#define GUI_MENU_LABEL_PREFS_DOMAIN     GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_PREFS_MSGID      "_Preferences"
#define GUI_MENU_LABEL_PREFS_MSGSTR     G_("_Preferences")

#define GUI_MENU_LABEL_EXPORT_DOMAIN    GETTEXT_PACKAGE         /* config.h */
#define GUI_MENU_LABEL_EXPORT_MSGID     N_("_Export")
#define GUI_MENU_LABEL_EXPORT_MSGSTR    _("_Export")

#define GUI_MENU_LABEL_INFO_DOMAIN      GETTEXT_PACKAGE         /* config.h */
#define GUI_MENU_LABEL_INFO_MSGID       N_("Project Info")
#define GUI_MENU_LABEL_INFO_MSGSTR      _("Project Info")

#define GUI_MENU_LABEL_QUIT_DOMAIN      GUI_GTK_GETTEXT_DOMAIN
#define GUI_MENU_LABEL_QUIT_MSGID       "_Quit"
#define GUI_MENU_LABEL_QUIT_MSGSTR      G_("_Quit")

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
