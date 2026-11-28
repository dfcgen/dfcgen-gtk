/**
 * \file        main.c
 * \brief       DFCGen main file.
 * \note        Initial main.c file generated with \em Glade for GTK 2.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#include "gui.h"             /* includes config.h (include before all others) */
#include "cfgSettings.h"
#include "dfcProject.h"
#include "mainDlg.h"
#include "dialogSupport.h"  /* dlgSupportSetOptions() */
#include "filterSupport.h"  /* filterSupportSetOptions() */

#include <gtk/gtk.h>


int main (int argc, char *argv[])
{
    GtkWidget *topWidget;
    const CFG_GENERAL_SETTINGS *pPrefs;

#ifdef ENABLE_NLS
    gchar* localedir = getPackageDirectory (DIR_ID_LOCALE);

#ifdef G_OS_WIN32
    /* bindtextdomain() is not UTF-8 aware
     */
    gchar* tmp = g_win32_locale_filename_from_utf8 (localedir);

    g_free (localedir);
    localedir = tmp;
#endif /* G_OS_WIN32 */

    bindtextdomain (GETTEXT_PACKAGE, localedir);
    g_free (localedir);
    bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
    textdomain (GETTEXT_PACKAGE);
#endif

  gtk_init (&argc, &argv);
  topWidget = gtk_window_new (GTK_WINDOW_TOPLEVEL);

  pPrefs = cfgCacheSettings (topWidget); /* get general settings from config file */
  filterSupportSetOptions (pPrefs->zeroCoeff);
  dlgSupportSetOptions (pPrefs->outPrec);

  mainDlgCreate (topWidget, pPrefs);
  gtk_widget_show (topWidget);
  designDlgRedraw (topWidget);         /* adopt layout to restored settings */
  gtk_main ();
  cfgFlushSettings ();

  return 0;
} /* main() */
