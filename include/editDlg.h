/**
 * \file        editDlg.h
 * \brief       Interface to dialog functions of \e Edit menu.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef EDITDLG_H
#define EDITDLG_H


/* INCLUDE FILES **************************************************************/

#include "gui.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* EXPORTED FUNCTIONS *********************************************************/


/* FUNCTION *******************************************************************/
/** \e Activate event callback emitted when the \e Preferences menuitem is selected
 *  from \e Edit menu.
 *
 *  \param widget       \e Edit \e Preferences widget (GtkMenuItem on event
 *                      \e activate or GtkToolButton on event \e clicked),
 *                      which causes this call.
 *  \param user_data    User data set when the signal handler was connected (unused).
 *
 ******************************************************************************/
    void editDlgPreferencesActivate (GtkWidget* widget, gpointer user_data);



/* FUNCTION *******************************************************************/
/** \e Activate event callback emitted when the \e Info menuitem is selected
 *  from \e Edit menu.
 *
 *  \param widget       \e Edit \e Info widget (GtkMenuItem on event
 *                      \e activate or GtkToolButton on event \e clicked),
 *                      which causes this call.
 *  \param user_data    User data set when the signal handler was connected (unused).
 *
 ******************************************************************************/
    void editDlgInfoActivate (GtkWidget* widget, gpointer user_data);



#ifdef  __cplusplus
}
#endif


#endif /* EDITDLG_H */
