/**
 * \file        miscDesignDlg.h
 * \brief       Miscellaneous FIR/IIR design dialogs.
 * \note        Includes raw filters (filters without a design, except \f$f_{Sample}\f$).
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef MISCFLT_DESIGNDLG_H
#define MISCFLT_DESIGNDLG_H


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "cfgSettings.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* GLOBAL TYPE DECLARATIONS ***************************************************/



/* GLOBAL CONSTANT DECLARATIONS ***********************************************/


/* GLOBAL VARIABLE DECLARATIONS ***********************************************/


/* GLOBAL MACRO DEFINITIONS ***************************************************/


/* EXPORTED FUNCTIONS *********************************************************/


/* FUNCTION *******************************************************************/
/** Misc filter design dialog creation function.
 *
 *  \note There is no design for raw filters (except the cutoff frequency).
 *
 *  \param topWidget    Toplevel widget.
 *  \param boxDesignDlg The box widget to be used for the filter dialog.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
    void miscDesignDlgCreate (GtkWidget *topWidget, GtkWidget *boxDesignDlg,
                              const CFG_GENERAL_SETTINGS* pPrefs);


/* FUNCTION *******************************************************************/
/** Misc filter design dialog preset function. Restores all states of dialog
 *  elements from design data of a Misc filter.
 *
 *  \param topWidget    Toplevel widget.
 *  \param pDesign      Pointer to misc filter design data.
 *  \param pFilter      Pointer to filter coefficients (only member \a f0 used).
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
    void miscDesignDlgPreset (GtkWidget *topWidget,
                              const MISCFLT_DESIGN *pDesign,
                              const FLTCOEFF *pFilter,
                              const CFG_GENERAL_SETTINGS* pPrefs);


/* FUNCTION *******************************************************************/
/** Raw filter design dialog destroy function.
 *
 *  \note If the dialog is not active the function does nothing.
 *
 *  \param topWidget    Toplevel widget.
 *
 ******************************************************************************/
    void miscDesignDlgDestroy (GtkWidget *topWidget);


/* FUNCTION *******************************************************************/
/** Checks whether the misc filter design dialog is active or not.
 *
 *  \param topWidget    Toplevel widget.
 *
 *  \return             TRUE if the dialog is active (the main-widget of
 *                      misc dialog found), else FALSE.
 ******************************************************************************/
    BOOL miscDesignDlgActive (GtkWidget *topWidget);


/* FUNCTION *******************************************************************/
/** Miscellaneous FIR/IIR filter design dialog \e Apply function.
 *
 *  \param topWidget    Toplevel widget.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success, or
 *                      a warning about tolerable errors (but filter valid),
 *                      else a failure indication from \ref flterr.
 ******************************************************************************/
    int miscDesignDlgApply (GtkWidget *topWidget,
                            const CFG_GENERAL_SETTINGS* pPrefs);


#ifdef  __cplusplus
}
#endif


#endif /* MISCFLT_DESIGNDLG_H */
