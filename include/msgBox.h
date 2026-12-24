/**
 * \file        msgBox.h
 * \brief       Message box helper functions.
 * \copyright   Copyright (C) 2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef MSG_BOX_H
#define MSG_BOX_H


/* INCLUDE FILES ************************************************************/

#include "gui.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* GLOBAL TYPE DECLARATIONS *************************************************/



/* EXPORTED FUNCTIONS *******************************************************/


/* FUNCTION *****************************************************************/
/** Yes/No question message box.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 *  \return             GTK response values from gtk_dialog_run(),
 *                      for example \c GTK_RESPONSE_YES.
 ****************************************************************************/
    gint msgBoxAsk (GtkWidget* parent, const char* format, ...);


/* FUNCTION *****************************************************************/
/** Generic warning message box.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 ****************************************************************************/
    void msgBoxWarn (GtkWidget* parent, const char* format, ...);


/* FUNCTION *****************************************************************/
/** Generic error message box.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param format       Printf like format string.
 *  \param ...          Arguments associated with format string.
 *
 ****************************************************************************/
    void msgBoxError (GtkWidget* parent, const char* format, ...);


/* FUNCTION *****************************************************************/
/** File error message box.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param err          GLib error pointer, which might be \c NULL.
 *  \param format       Printf like format string, contaning a single '%s'.
 *  \param filename     Filename in filesystem coding (must not be UTF-8),
 *                      which is used as argument into the format string.
 *
 ****************************************************************************/
    void msgBoxFileErr (GtkWidget* parent, const GError *err,
                        const char* format, const char* filename);



/* FUNCTION *****************************************************************/
/** A little (message box) dialog, which allows to change a float value.
 *
 *  \param parent       Parent (top-level) widget.
 *  \param title        Title of window.
 *  \param name         Label to put before the \c GtkEntry text field.
 *  \param comment      An introduction displayed at top of the dialog (may be
 *                      NULL, then nothing is displayed at top position).
 *  \param pResult      Pointer to result buffer, which must be initialized
 *                      with a default value.
 *
 *  \return             TRUE on success, FALSE if the user has canceled.
 ****************************************************************************/
    BOOL msgBoxEditFloat (GtkWidget *parent, char *title, char *name,
                          char *comment, double *pResult);



#ifdef  __cplusplus
}
#endif


#endif /* MSG_BOX_H */
