/**
 * \file        helpDlg.h
 * \brief       Interface to dialog functions associated with the \e Help menu.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef HELPDLG_H
#define HELPDLG_H


/* INCLUDE FILES **************************************************************/

#include "gui.h"



#ifdef  __cplusplus
extern "C" {
#endif


/* EXPORTED FUNCTIONS *********************************************************/


/* FUNCTION *******************************************************************/
/** \e About dialog (activated from menu item \e Help \e About).
 *
 *  \param menuitem     \e Help \e About menu item.
 *  \param user_data    User data as passed to function g_signal_connect (unused).
 *
 *  \return     Widget pointer.
 ******************************************************************************/
    void helpDlgMenuAboutActivate (GtkMenuItem* menuitem, gpointer user_data);



#if PACKAGE_HELP_ENABLE

/* FUNCTION *******************************************************************/
/** \e Manual request (activated from menu item \e Help \e Manual).
 *
 *  \param menuitem     \e Help \e Manual menu item.
 *  \param user_data    User data as passed to function g_signal_connect (unused).
 *
 *  \return     Widget pointer.
 ******************************************************************************/
    void helpDlgMenuManualActivate (GtkMenuItem* menuitem, gpointer user_data);

#endif /* PACKAGE_HELP_ENABLE */


#ifdef  __cplusplus
}
#endif


#endif /* HELPDLG_H */
