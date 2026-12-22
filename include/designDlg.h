/**
 * \file        designDlg.h
 * \brief       Design (synthesis) dialog handler.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef DESIGNDLG_H
#define DESIGNDLG_H


/* INCLUDE FILES **************************************************************/

#include "dialogSupport.h"
#include "miscFilter.h"
#include "linFirFilter.h"
#include "stdIirFilter.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* GLOBAL TYPE DECLARATIONS ***************************************************/


/** First four common elements in a designs.
 */
typedef struct
{
    int type;            /**< Filter type. \attention Must be the 1st element */
    int order;       /**< Order of filter. \attention Must be the 2nd element */
    double cutoff;  /**< Cutoff frequency. \attention Must be the 3rd element */
    FTRDESIGN ftr; /**< Frequency transformation data. \attention Must be the 4th element */
} DESIGNDLG_COMMON;


/** Dialog data of a filter.
 */
typedef union dlg
{
    MISCFLT_DESIGN miscFlt;             /**< Miscellaneous filter design data */
    LINFIR_DESIGN linFir;                           /**< Lin. FIR design data */
    STDIIR_DESIGN stdIir;                /**< Standard IIR filter design data */
    DESIGNDLG_COMMON all;     /**< For generic access (not a specific design) */
} DESIGNDLG;



/* GLOBAL CONSTANT DECLARATIONS ***********************************************/

#define DESIGN_DLG_OBJREF_VBOX_DESIGN   DLG_MAKE_OBJREF("vboxDesignDlg") /**< Design dialog (vertical) \c GtkBox */
#define DESIGN_DLG_OBJREF_COMBO_CLASS   DLG_MAKE_OBJREF("comboFilterClass") /**< Filter class \c GtkComboBox */
#define DESIGN_DLG_OBJREF_DRAW_ROOTS    DLG_MAKE_OBJREF("rootsDrawArea") /**< \c GtkDrawingArea for roots display */



/* EXPORTED FUNCTIONS *********************************************************/


/* FUNCTION *******************************************************************/
/** Determines error/success after filter synthesis and throws user
 *  messages accordingly.
 *
 *  \param topWidget    Top level widget (or any in chain).
 *  \param err          Error returned from filter/system synthesis.
 *  \param msg          Default error message (if \p err does not indicate
 *                      a specific failure).
 *  \return             \c FALSE on critical errors, \c TRUE on success (or
 *                      on tolerable errors, called warning in \ref flterr).
 ******************************************************************************/
BOOL designDlgIsSuccess (GtkWidget* topWidget, int err, const char* msg);



/* FUNCTION *******************************************************************/
/** This function should be called, if the design dialog (box) is realized.
 *
 *
 *  \param topWidget    Top level widget (or any in chain).
 *  \param user_data    Pointer to user data (unused).
 *
 *  \return             Nothing.
 ******************************************************************************/
    void designDlgBoxRealize (GtkWidget *topWidget, gpointer user_data);


/* FUNCTION *******************************************************************/
/** This function is called if the filter class changes.
 *
 *
 *  \param combobox     Filter class combobox widget.
 *
 *  \return             Nothing.
 ******************************************************************************/
    void designDlgOnFilterComboChanged (GtkComboBox* combobox, gpointer user_data);



/* FUNCTION *******************************************************************/
/** Re-draws the filter design dialog from (may be new/del) project data.
 *
 *  \param topWidget    Top level widget.
 *
 ******************************************************************************/
    void designDlgRedraw (GtkWidget *topWidget);


/* FUNCTION *******************************************************************/
/** This function should be called if the \e Apply button emits the \e clicked
 *  signal.
 *
 *  \param button       \e Apply button widget handle.
 *  \param data         User data as passed to function g_signal_connect. In
 *                      that case (here) it is the filter class combobox widget
 *                      handle.
 *
 ******************************************************************************/
void designDlgApply (GtkButton *button, gpointer data);



#if PACKAGE_HELP_ENABLE

/* FUNCTION *******************************************************************/
/** This function should be called if the \e Help button emits the \e clicked
 *  signal.
 *
 *  \param button       \e Help button widget handle.
 *  \param data         User data as passed to function g_signal_connect. In
 *                      that case (here) it is the filter class combobox widget
 *                      handle.
 *
 ******************************************************************************/
void designDlgHelp (GtkButton *button, gpointer data);

#endif /* PACKAGE_HELP_ENABLE */


#ifdef  __cplusplus
}
#endif


#endif /* DESIGNDLG_H */
