/**
 * \file        cfgSettings.h
 * \brief       DFCGen configuration settings.
 * \note        All double values written to the configuration file are
 *              formatted in the "C" locale for \c LC_NUMERIC.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef CFGSETTINGS_H
#define CFGSETTINGS_H


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "cairoPlot.h"
#include "responsePlot.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* GLOBAL TYPE DECLARATIONS ***************************************************/

/** General configuration settings (preferences).
 */
typedef struct
{
    /* in-/output (GUI) settings */
    PLOT_UNIT timeUnit;            /**< Time unit to be used for in-/output */
    PLOT_UNIT frequUnit;      /**< Frequency unit to be used for in-/output */
    int outPrec;                      /**< Output precision (see \c printf) */

    /* synthesis settings */
    double zeroCoeff;            /**< Treat coeff zero if below this value */

    /* analysis settings */
    unsigned flags;                                             /**< Flags */

    /**
     * This define is used within CFG_GENERAL_SETTINGS::flags, indicating
     * "Suppress roots calculation for stability analysis".
     */
#define CFG_PREFS_FLAG_ANLYS_NOROOTS    1

} CFG_GENERAL_SETTINGS;


/* EXPORTED FUNCTIONS *********************************************************/

/* FUNCTION *******************************************************************/
/** Reads the DFCGen configuration from XDG_CONFIG_DIR, the XDG user
 *  configuration directory (see XDG specification at
 *  http://www.freedesktop.org/Standards/basedir-spec).
 *
 *  \param widget       Top level widget used for default colors assignment.
 *
 *  \return    Pointer to current general settings.
 ******************************************************************************/
    const CFG_GENERAL_SETTINGS* cfgCacheSettings (GtkWidget *widget);


/* FUNCTION *******************************************************************/
/** Writes the DFCGen configuration to XDG_CONFIG_DIR, the XDG user
 *  configuration directory (see XDG specification at
 *  http://www.freedesktop.org/Standards/basedir-spec).
 *
 *  \return             Zero on success, else an error number.
 ******************************************************************************/
    int cfgFlushSettings (void);


/* FUNCTION *******************************************************************/
/** Gets the general configuration settings (preferences).
 *
 *  \return    Pointer to general preferences.
 ******************************************************************************/
    const CFG_GENERAL_SETTINGS* cfgGetGeneralPrefs (void);


/* FUNCTION *******************************************************************/
/** Sets new general configuration settings (preferences).
 *
 *  \param newPrefs     Pointer to new preferences.
 *
 ******************************************************************************/
    void cfgSetGeneralPrefs (CFG_GENERAL_SETTINGS* newPrefs);


/* FUNCTION *******************************************************************/
/** Saves the response window configuration settings. It is assumed that the
 *  response window is closed when calling this function.
 *
 *  \param type         Type of response plot/window.
 *  \param pDiag        Pointer to plot which holds the current settings.
 *
 ******************************************************************************/
    void cfgSaveResponseSettings (RESPONSE_TYPE type, PLOT_DIAG* pDiag);



/* FUNCTION *******************************************************************/
/** Restores the response window configuration settings. It is assumed that the
 *  response window is visible when calling this function with a valid \a pDiag
 *  pointer.
 *
 *  \param type         Type of response plot/window.
 *  \param pDiag        Pointer to plot which gets the settings from last
 *                      session. If \a pDiag is NULL, then the last
 *                      \e Visibility state is returned.
 *
 *  \return             TRUE if the response window should be visible (on),
 *                      FALSE if not (off).
 *
 ******************************************************************************/
    BOOL cfgRestoreResponseSettings (RESPONSE_TYPE type, PLOT_DIAG* pDiag);



#ifdef  __cplusplus
}
#endif


#endif /* CFGSETTINGS_H */
