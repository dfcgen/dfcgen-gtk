/**
 * \file        linFirDesignDlg.h
 * \brief       Linear FIR filter dialog functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef LINFIRDESIGNDLG_H
#define LINFIRDESIGNDLG_H


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "cfgSettings.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* EXPORTED FUNCTIONS *********************************************************/


/* FUNCTION *******************************************************************/
/** Linear FIR filter design dialog creation function. This function is
 *  called if a linear FIR filter shall be designed.
 *
 *  \param topWidget    Toplevel widget.
 *  \param boxDesignDlg GtkVBox widget, which is the container for the dialog.
 *                      The dialog must be mapped to row 1 of it.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
    void linFirDesignDlgCreate (GtkWidget *topWidget, GtkWidget *boxDesignDlg,
                                const CFG_GENERAL_SETTINGS* pPrefs);


/* FUNCTION *******************************************************************/
/** Linear FIR filter design dialog preset function. Restores all states
 *  of dialog elements from design data of a linear FIR filter.
 *
 *  \param topWidget    Toplevel widget.
 *  \param pDesign      Pointer to linear FIR design data.
 *  \param pFilter      Pointer to filter coefficients (only member \a f0 used
 *                      as input).
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
    void linFirDesignDlgPreset (GtkWidget *topWidget, const LINFIR_DESIGN *pDesign,
                                const FLTCOEFF *pFilter,
                                const CFG_GENERAL_SETTINGS* pPrefs);



/* FUNCTION *******************************************************************/
/** Linear FIR filter design dialog destroy function.
 *
 *  \note If the dialog is not active the function does nothing.
 *
 *  \param topWidget    Toplevel widget.
 *
 ******************************************************************************/
    void linFirDesignDlgDestroy (GtkWidget *topWidget);


/* FUNCTION *******************************************************************/
/** Linear FIR filter design dialog ready/apply function.
 *
 *  \param topWidget    Toplevel widget.
 *  \param pPrefs       Pointer to general preferences.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success, or
 *                      a warning about tolerable errors (but filter valid),
 *                      else a failure indication from \ref flterr.
 ******************************************************************************/
    int linFirDesignDlgApply (GtkWidget *topWidget,
                              const CFG_GENERAL_SETTINGS* pPrefs);



/* FUNCTION *******************************************************************/
/** Checks whether the linear FIR filter design dialog is active or not.
 *
 *  \param topWidget    Toplevel widget.
 *
 *  \return             TRUE if the dialog is active (the main-widget of
 *                      linear FIR dialog found), else FALSE.
 ******************************************************************************/
    BOOL linFirDesignDlgActive (GtkWidget *topWidget);


#ifdef  __cplusplus
}
#endif


#endif /* LINFIRDESIGNDLG_H */
