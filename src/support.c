/**
 * \file        support.c
 * \brief       Small GDK/GTK support functions, defines and macros.
 * \note        This file also includes some support for GNU \e gettext.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#include "gui.h"     /* includes base.h and config.h */
#include "support.h"

#include <string.h>  /* strlen() */


/* FUNCTION *******************************************************************/
/**
 *  \brief      Lookup for a widget from it's object reference string,
 *              using the association list in the related top-level widget.
 *
 *         Call it with the top-level widget in the component, or alternatively
 *         any widget in the component, and the name of the widget you want
 *         returned.  The function first traverses up to the top-level widget,
 *         then uses \c g_object_get_data() to look-up \p name. This \e GLib
 *         function gets a named field from the objects table of associations.
 *
 *  \param[in]  widget  Starting point widget to search the top-level widget.
 *  \param[in]  name    Name of widget to be searched for.
 *
 *  \return             Pointer to widget, if found, else NULL.
 ******************************************************************************/
GtkWidget* lookupWidget (GtkWidget* widget, const gchar* name)
{
    GtkWidget *parent;

    for (;;)
    {
        if (GTK_IS_MENU (widget))
        {
            parent = gtk_menu_get_attach_widget (GTK_MENU (widget));
        } /* if */
        else
        {
            parent = gtk_widget_get_parent (widget);
        } /* else */

        if (parent == NULL)
        {
            break;
        } /* if */

        widget = parent;
    } /* for */

    return (GtkWidget*) g_object_get_data (G_OBJECT (widget), name);
} /* lookupWidget() */



/* FUNCTION *******************************************************************/
/** \brief This function returns a path to a directory, using UTF-8 encoding.
 *
 *  \param[in] dir_id   Directory identifier.
 *
 *  \return             A newly allocated string that must be freed with g_free().
 ******************************************************************************/
gchar* getPackageDirectory (DIRECTORY_ID dir_id)
{
    static const gchar* pkgdir[DIR_ID_SIZE] =
    {
        [DIR_ID_TEMPLATES] = PACKAGE_TEMPLATES_DIR,
        [DIR_ID_PIXMAPS] = PACKAGE_PIXMAPS_DIR,
        [DIR_ID_FILTERS] = PACKAGE_FILTERS_DIR,
        [DIR_ID_LOCALE] = PACKAGE_LOCALE_DIR,
        [DIR_ID_HELP] = PACKAGE_HELP_DIR
    };

    gchar* path;

#ifdef G_OS_WIN32
    gchar* root = g_win32_get_package_installation_directory_of_module (NULL);

    if (root != NULL)                       /* installation directory found? */
    {
        const gchar* pStart = pkgdir[dir_id];
        const gchar* pEnd = pStart + strlen (pStart);

        DEBUG_LOG ("Trying to determine sub-directory from '%s'", pStart);

        while ((pEnd != pStart) && (*pEnd != '/'))
        {
            --pEnd;
        } /* while */

        if (*pEnd == '/')
        {
            ++pEnd;
        } /* if */

        path = g_build_filename (root, "share", pEnd, NULL);

        g_free (root);
        DEBUG_LOG ("Sub-directory '%s' mapped to '%s'", pEnd, path);
    } /* if */
    else /* use the MinGW path */
#endif
    path = g_strdup (pkgdir[dir_id]);

    if (path == NULL)
    {
        g_critical (_("Couldn't locate package sub-directory no. %d"), dir_id);
    } /* if */

    return path;
} /* getPackageDirectory() */
