/**
 * \file        designDlg.c
 * \brief       Design (synthesis) dialog management.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "filterSupport.h"
#include "msgBox.h"
#include "mainDlg.h"
#include "designDlg.h"
#include "linFirDesignDlg.h"
#include "stdIirDesignDlg.h"
#include "miscDesignDlg.h"
#include "dfcProject.h"


/* LOCAL TYPE DECLARATIONS ****************************************************/

typedef void (*DESIGNDLG_CREATE_FUNC)(GtkWidget *topWidget,
                                      GtkWidget *boxWidget,
                                      const CFG_GENERAL_SETTINGS* pPrefs);
typedef void (*DESIGNDLG_PRESET_FUNC)(GtkWidget *topWidget,
                                      const DESIGNDLG *pDesign,
                                      const FLTCOEFF *pFilter,
                                      const CFG_GENERAL_SETTINGS* pPrefs);
typedef void (*DESIGNDLG_DESTROY_FUNC)(GtkWidget *topWidget);
typedef int (*DESIGNDLG_APPLY_FUNC)(GtkWidget *topWidget,
                                    const CFG_GENERAL_SETTINGS* pPrefs);
typedef BOOL (*DESIGNDLG_ACTIVE_FUNC)(GtkWidget *topWidget);


/** Design dialog descriptor.
 */
typedef struct
{
    char *help;                                                 /**< Help URI */
    DESIGNDLG_CREATE_FUNC create;        /**< Design dialog creation function */
    DESIGNDLG_PRESET_FUNC preset;          /**< Design dialog preset function */
    DESIGNDLG_DESTROY_FUNC destroy;       /**< Design dialog destroy function */
    DESIGNDLG_APPLY_FUNC apply;             /**< Design dialog apply function */
    DESIGNDLG_ACTIVE_FUNC active;    /**< Design dialog active check function */
} DESIGNDLG_DESC;


/* LOCAL VARIABLE DEFINITIONS *************************************************/

static DESIGNDLG_DESC dlgDesc[FLTCLASS_SIZE] =
{
    {                                                      /* FLTCLASS_MISC */
        GUI_HELP_URI_DESIGN_MISC,
        miscDesignDlgCreate, (DESIGNDLG_PRESET_FUNC)miscDesignDlgPreset,
        miscDesignDlgDestroy, miscDesignDlgApply, miscDesignDlgActive
    },
    {                                                    /* FLTCLASS_LINFIR */
        GUI_HELP_URI_DESIGN_LINFIR,
        linFirDesignDlgCreate, (DESIGNDLG_PRESET_FUNC)linFirDesignDlgPreset,
        linFirDesignDlgDestroy, linFirDesignDlgApply, linFirDesignDlgActive
    },
    {                                                    /* FLTCLASS_STDIIR */
        GUI_HELP_URI_DESIGN_STDIIR,
        stdIirDesignDlgCreate, (DESIGNDLG_PRESET_FUNC)stdIirDesignDlgPreset,
        stdIirDesignDlgDestroy, stdIirDesignDlgApply, stdIirDesignDlgActive
    }
};


/* LOCAL FUNCTION DECLARATIONS ************************************************/

static void designDlgAdopt (GtkWidget *topWidget, FLTCLASS type);


/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** Adopt design dialog layout to passed-in filter class type.
 *
 *  \param topWidget    Top level widget.
 *  \param type         Filter class (may be FLTCLASS_NOTDEF).
 *
 ******************************************************************************/
static void designDlgAdopt (GtkWidget *topWidget, FLTCLASS type)
{
    static FLTCLASS currentDlgType = FLTCLASS_NOTDEF;

    BOOL unspecified = (type < 0) || (type >= FLTCLASS_SIZE);
    GtkWidget* boxWidget =
        HOOKUP_OBJFIND (topWidget, DESIGN_DLG_OBJREF_VBOX_DESIGN);

    ASSERT (boxWidget != NULL);

    if (unspecified)
    {
        if (currentDlgType == FLTCLASS_NOTDEF)             /* the first call? */
        {
            type = FLTCLASS_DEFAULT;             /* set default startup value */
        } /* if */
        else
        {
            type = currentDlgType;                          /* change nothing */
        } /* if */
    } /* if */

    if (unspecified || (type != currentDlgType))
    {
        if (currentDlgType != FLTCLASS_NOTDEF)         /* not the first call? */
        {
            FLTCLASS i;

            for (i = 0; i < FLTCLASS_SIZE; i++)
            {
                dlgDesc[i].destroy (topWidget); /* does nothing if not active */
            } /* for */
        } /* if */

        dlgDesc[type].create (topWidget, boxWidget, cfgGetGeneralPrefs ());
        gtk_window_resize (GTK_WINDOW (topWidget), 1, 1); /* resize to minimum */
        currentDlgType = type;
    } /* if */
} /* designDlgAdopt() */




/* EXPORTED FUNCTION DEFINITIONS **********************************************/


/* FUNCTION *******************************************************************/
/** Determines error/success after filter synthesis and throws user
 *  messages accordingly.
 *
 *  \param topWidget    Top level widget.
 *  \param err          Error returned from filter/system synthesis.
 *  \param msg          Default error message (if \p err does not indicate
 *                      a specific failure).
 *  \return             \c FALSE on critical errors, \c TRUE on success (or
 *                      on tolerable errors, called warning in \ref flterr).
 ******************************************************************************/
BOOL designDlgIsSuccess (GtkWidget* topWidget, int err, const char* msg)
{
    switch (err)
    {
        case FLTERR_NONE:                                       /* no error */
        case FLTERR_FAIL_DLGMSG:      /* dialog error message already shown */
            break;

        case FLTERR_WARN_COEFFS:
            msgBoxWarn (topWidget,
                        _("Filter generation has dropped some (near zero) "
                          "coefficients, but the filter is still valid."));
            break;

        case FLTERR_FAIL_INVAL:
            msgBoxError (topWidget,
                         _("Filter generation failed, because there are input "
                           "parameters that simply don’t go together.\n"
                           "Examples are cutoff vs. sampling frequency or "
                           "the ripple/stop attenuation vs. modular angle."));
            break;

        default:
            if (FLTERR_FAILURE (err) && (msg != NULL))
            {
                msgBoxError (topWidget, msg);      /* default error message */
            } /* if */

            break;
    } /* switch */

    return FLTERR_TOLERABLE (err);
} /* designDlgIsSuccess() */


/* FUNCTION *******************************************************************/
/** This function should be called, if the design dialog (box) is realized.
 *
 *
 *  \param topWidget    Top level widget (or any in chain).
 *  \param user_data    Pointer to user data as passed to g_signal_connect()
 *                      for the \e realize event (unused).
 *
 ******************************************************************************/
void designDlgBoxRealize (GtkWidget *topWidget, gpointer user_data)
{
    GtkWidget* classWidget;

    FLTCLASS index = dfcPrjGetDesign (NULL);

    ASSERT (topWidget != NULL);
    classWidget = HOOKUP_OBJFIND (topWidget, DESIGN_DLG_OBJREF_COMBO_CLASS);
    ASSERT (classWidget != NULL);

    if ((index < 0) || (index >= FLTCLASS_SIZE))
    {
        index = FLTCLASS_DEFAULT;              /* set default startup value */
    } /* if */

    /* The following call emits a "changed" event, which then forces
     * execution of designDlgAdopt().
     */
    gtk_combo_box_set_active (GTK_COMBO_BOX (classWidget), index);

} /* designDlgBoxRealize() */


/* FUNCTION *******************************************************************/
/** This function is called if the filter class changes.
 *
 *
 *  \param combobox     Filter class combobox widget.
 *  \param user_data    User data of \e changed event (unused).
 *
 ******************************************************************************/
void designDlgOnFilterComboChanged (GtkComboBox* combobox, gpointer user_data)
{
    FLTCLASS index = gtk_combo_box_get_active (combobox);
    GtkWidget* topWidget = gtk_widget_get_toplevel (GTK_WIDGET (combobox));

    ASSERT ((topWidget != NULL) && GTK_IS_WINDOW (topWidget));
    ASSERT (index < FLTCLASS_SIZE);

    designDlgAdopt (topWidget, index);

} /* designDlgOnFilterComboChanged() */



/* FUNCTION *******************************************************************/
/** Re-draws the filter design dialog from (may be new/del) project data.
 *
 *  \param topWidget    Top level widget.
 *
 ******************************************************************************/
void designDlgRedraw (GtkWidget *topWidget)
{
    DESIGNDLG design;
    FLTCLASS type = dfcPrjGetDesign (&design);

    designDlgAdopt (topWidget, type);

    if (type != FLTCLASS_NOTDEF)
    {
        gtk_combo_box_set_active (
            GTK_COMBO_BOX (
                HOOKUP_OBJFIND (topWidget, DESIGN_DLG_OBJREF_COMBO_CLASS)),
            type);

        dlgDesc[type].preset (topWidget, &design, dfcPrjGetFilter (),
                              cfgGetGeneralPrefs ());
    } /* if */
} /* designDlgRedraw() */



/* FUNCTION *******************************************************************/
/** This function is called if the \e Apply button emits the \e clicked signal.
 *
 *  \param button       \e Apply button widget handle.
 *  \param data         User data as passed to function g_signal_connect. In
 *                      that case (here) it is the filter class combobox widget
 *                      handle.
 *
 ******************************************************************************/
void designDlgApply (GtkButton *button, gpointer data)
{
    int err;

    GtkWidget *topWidget = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkComboBox* comboFltClass = GTK_COMBO_BOX (data);
    FLTCLASS type = gtk_combo_box_get_active (comboFltClass);

    ASSERT ((topWidget != NULL) && GTK_IS_WINDOW (topWidget));

    if (type >= 0)
    {
        gint ack = GTK_RESPONSE_YES;

        if (dfcPrjGetFlags () & DFCPRJ_FLAG_SUPERSEDED)
        {
            ack = msgBoxAsk (topWidget,
                             _("Somewhere along the way you made some direct "
                               "changes at the coefficients of current filter.\n"
                               "Would you really forget these changes and "
                               "generate new filter coefficients?"));
        } /* if */

        if (ack == GTK_RESPONSE_YES)                         /* apply really? */
        {
            err = dlgDesc[type].apply (topWidget, cfgGetGeneralPrefs ());

            if (designDlgIsSuccess (
                    topWidget, err,
                    _("Cannot generate such a filter. Please check sample"
                      " frequency, order and other design parameters.")))
            {
                mainDlgUpdate ();          /* notify change of coefficients */
            } /* if */
        } /* if */
    } /* if */

} /* designDlgApply() */



/* FUNCTION *******************************************************************/
/** This function is called if the \e Help button emits the \e clicked signal.
 *
 *  \param button       \e Help button widget handle.
 *  \param data         User data as passed to function g_signal_connect. In
 *                      that case (here) it is the filter class combobox widget
 *                      handle.
 *
 ******************************************************************************/
void designDlgHelp (GtkButton *button, gpointer data)
{
#if PACKAGE_HELP_ENABLE
    char* uri;

    GtkComboBox* comboFltClass = GTK_COMBO_BOX (data);
    FLTCLASS type = gtk_combo_box_get_active (comboFltClass);

    if (type >= 0)
    {
        uri = dlgDesc[type].help;
    } /* if */
    else
    {
        uri = GUI_HELP_URI_DESIGN_UNDEF;
    } /* else */

    gtk_show_uri_on_window (
        GTK_WINDOW (gtk_widget_get_toplevel (GTK_WIDGET (button))),
        uri, GDK_CURRENT_TIME, NULL);

#else

    (void) button;
    (void) data;

#endif /* PACKAGE_HELP_ENABLE */

} /* designDlgHelp() */
