/**
 * \file        mainDlg.h
 * \brief       Main dialog management.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef MAINDLG_H
#define MAINDLG_H


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "cfgSettings.h" /* CFG_GENERAL_SETTINGS */


#ifdef  __cplusplus
extern "C" {
#endif


/* EXPORTED FUNCTIONS *********************************************************/


/* FUNCTION *******************************************************************/
/** DFCGen dialog creation.
 *
 *  \param rootWin      Top level widget, a \c GtkWindow.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
    void mainDlgCreate (GtkWidget *rootWin, const CFG_GENERAL_SETTINGS *pPrefs);


/* FUNCTION *******************************************************************/
/** Updates the statusbar (project info, system stability, etc).
 *
 ******************************************************************************/
    void mainDlgUpdateStatusbar (void);



/* FUNCTION *******************************************************************/
/** Redraw coefficients, roots, statusbar and response windows in main widget,
 *  but do not change the design dialog.
 ******************************************************************************/
    void mainDlgUpdate (void);



/* FUNCTION *******************************************************************/
/** Redraw of really all (design dialog, coefficients, roots, statusbar and
 *  response windows), plus assigning a window title from project filename.
 *
 *  \param filename     Associated filename in filesystem coding, or NULL to
 *                      reset.
 *
 ******************************************************************************/
    void mainDlgRedraw (const char* filename);



#ifdef  __cplusplus
}
#endif


#endif /* MAINDLG_H */
