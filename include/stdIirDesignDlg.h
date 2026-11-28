/**
 * \file        stdIirDesignDlg.h
 * \brief       Standard IIR filter dialog functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef STDIIRDESIGNDLG_H
#define STDIIRDESIGNDLG_H


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "cfgSettings.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* EXPORTED FUNCTIONS *********************************************************/


/* FUNCTION *******************************************************************/
/** Standard IIR filter design dialog creation function.
 *
 *  This function has to be called if a standard IIR filter shall be designed.
 *
 *
 *  \param topWidget    Toplevel widget.
 *  \param boxDesignDlg GtkVBox widget, which is the container for the dialog.
 *                      The dialog must be mapped to row 1 of it.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
    void stdIirDesignDlgCreate (GtkWidget *topWidget, GtkWidget *boxDesignDlg,
                                const CFG_GENERAL_SETTINGS* pPrefs);


/* FUNCTION *******************************************************************/
/** Standard IIR filter design dialog preset function. Restores all states
 *  of dialog elements from design data of a standard IIR filter.
 *
 *  \param topWidget    Toplevel widget.
 *  \param pDesign      Pointer to standard IIR design data.
 *  \param pFilter      Pointer to filter coefficients (only member \a f0 used).
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
void stdIirDesignDlgPreset (GtkWidget *topWidget, const STDIIR_DESIGN *pDesign,
                            const FLTCOEFF *pFilter,
                            const CFG_GENERAL_SETTINGS* pPrefs);


/* FUNCTION *******************************************************************/
/** Standard IIR filter design dialog destroy function.
 *
 *  \note If the dialog is not active the function does nothing.
 *
 *  \param topWidget    Toplevel widget.
 *
 ******************************************************************************/
    void stdIirDesignDlgDestroy (GtkWidget *topWidget);


/* FUNCTION *******************************************************************/
/** Checks whether the standard IIR filter design dialog is active or not.
 *
 *  \param topWidget    Toplevel widget.
 *
 *  \return             TRUE if the dialog is active (the main-widget of
 *                      standard IIR dialog found), else FALSE.
 ******************************************************************************/
    BOOL stdIirDesignDlgActive (GtkWidget *topWidget);


/* FUNCTION *******************************************************************/
/** Standard IIR filter design dialog ready/apply function.
 *
 *  \param topWidget    Toplevel widget.
 *  \param pPrefs       Pointer to general preferences.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success, or
 *                      a warning about tolerable errors (but filter valid),
 *                      else a failure indication from \ref flterr.
 ******************************************************************************/
    int stdIirDesignDlgApply (GtkWidget *topWidget,
                              const CFG_GENERAL_SETTINGS* pPrefs);


#ifdef  __cplusplus
}
#endif


#endif /* STDIIRDESIGNDLG_H */
