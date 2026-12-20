/**
 * \file        helpDlg.c
 * \brief       Dialog functions associated with the \e Help menu.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES **************************************************************/

#include "dialogSupport.h"
#include "helpDlg.h"


/* EXPORTED FUNCTION DEFINITIONS **********************************************/


/* FUNCTION *******************************************************************/
/** \e About dialog (activated from menu item \e Help \e About).
 *
 *  \param menuitem     \e Help \e About menu item.
 *  \param user_data    User data as passed to function g_signal_connect (unused).
 *
 *  \return     Widget pointer.
 ******************************************************************************/
void helpDlgMenuAboutActivate (GtkMenuItem* menuitem, gpointer user_data)
{
    static const gchar *authors[] = {PACKAGE_AUTHOR, NULL};
    static const gchar *documenters[] = {PACKAGE_AUTHOR, NULL};

    GdkPixbuf* pixbuf = dlgNewPixbufFromFile (PACKAGE_ICON);
    gchar* version = g_strdup_printf (_("Version %s"), VERSION);
    GtkWidget* dialog = gtk_about_dialog_new ();
    gtk_window_set_transient_for (
        GTK_WINDOW (dialog),
        GTK_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (menuitem))));
    gtk_window_set_destroy_with_parent (GTK_WINDOW (dialog), TRUE);

    gtk_about_dialog_set_version (GTK_ABOUT_DIALOG (dialog), version);
    g_free (version);

    gtk_about_dialog_set_program_name (GTK_ABOUT_DIALOG (dialog), PACKAGE);
    gtk_about_dialog_set_copyright (GTK_ABOUT_DIALOG (dialog), PACKAGE_COPYRIGHT);
    gtk_about_dialog_set_website (GTK_ABOUT_DIALOG (dialog), PACKAGE_URL);
    gtk_about_dialog_set_website_label (GTK_ABOUT_DIALOG (dialog), PACKAGE_URL);
    gtk_about_dialog_set_authors (GTK_ABOUT_DIALOG (dialog), authors);
    gtk_about_dialog_set_documenters (GTK_ABOUT_DIALOG (dialog), documenters);
    gtk_about_dialog_set_translator_credits (GTK_ABOUT_DIALOG (dialog),
                                             _("translator-credits"));

    if (pixbuf != NULL)
    {
        gtk_about_dialog_set_logo (GTK_ABOUT_DIALOG (dialog), pixbuf);
        g_object_unref (pixbuf);
    } /* if */

    (void) gtk_dialog_run (GTK_DIALOG (dialog));
    gtk_widget_destroy (dialog);

} /* helpDlgMenuAboutActivate() */



/* FUNCTION *******************************************************************/
/** \e Manual request (activated from menu item \e Help \e Manual).
 *
 *  \param menuitem     \e Help \e Manual menu item.
 *  \param user_data    User data as passed to function g_signal_connect (unused).
 *
 *  \return     Widget pointer.
 ******************************************************************************/
void helpDlgMenuManualActivate (GtkMenuItem* menuitem, gpointer user_data)
{

#if PACKAGE_HELP_ENABLE

    gtk_show_uri_on_window (
        GTK_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (menuitem))),
        GUI_HELP_URI_MANUAL, GDK_CURRENT_TIME, NULL);

#endif /* PACKAGE_HELP_ENABLE */

} /* helpDlgMenuManualActivate() */
