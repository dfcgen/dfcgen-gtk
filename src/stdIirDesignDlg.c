/**
 * \file        stdIirDesignDlg.c
 * \brief       Standard IIR filter dialog functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "dfcgen.h"
#include "cfgSettings.h"
#include "projectFile.h"
#include "stdIirFilter.h"
#include "filterSupport.h"
#include "dialogSupport.h"
#include "msgBox.h"
#include "stdIirDesignDlg.h"


/* LOCAL TYPE DECLARATIONS ****************************************************/

/** Standard IIR filter characteristic
 */
typedef struct
{
    STDIIR_TYPE type;            /**< Associated characteristic (type of IIR) */
    GtkWidget* btn;                       /**< Associated radio button widget */
    char* name;               /**< Radio button text (name of characteristic) */
    BOOL hasRipple;     /**< TRUE if ripple attenuation is an input parameter */
    BOOL hasStopband; /**< TRUE if stopband attenuation is an input parameter */
    BOOL hasAngle;                   /**< TRUE if angle is an input parameter */
} STDIIR_DLG_CHAR;


/* LOCAL CONSTANT DEFINITIONS *************************************************/

/** Label for center frequency
 */
#define STDIIRDLG_TEXT_LABEL_CENTER     N_("f<sub>Center</sub>")

/** Label for cutoff frequency
 */
#define STDIIRDLG_TEXT_LABEL_CUTOFF     N_("f<sub>Cutoff</sub>")


#define STDIIRDLG_OBJREF_WIDGET_MAIN    DLG_MAKE_OBJREF("stdIirDesignDlgMain")
#define STDIIRDLG_OBJREF_COMBO_FTR      DLG_MAKE_OBJREF("comboFtrType")
#define STDIIRDLG_OBJREF_ENTRY_BANDW    DLG_MAKE_OBJREF("entryBandwidth")
#define STDIIRDLG_OBJREF_LABEL_CENTER   DLG_MAKE_OBJREF("labelCenterF")
#define STDIIRDLG_OBJREF_CHKBTN_GEOMETRIC DLG_MAKE_OBJREF("checkGeometric")
#define STDIIRDLG_OBJREF_ENTRY_CENTER   DLG_MAKE_OBJREF("entryCenterF")
#define STDIIRDLG_OBJREF_ENTRY_CUTOFF   DLG_MAKE_OBJREF("entryCutF")
#define STDIIRDLG_OBJREF_ENTRY_SAMPLE   DLG_MAKE_OBJREF("entrySampleF")
#define STDIIRDLG_OBJREF_SPIN_DEGREE    DLG_MAKE_OBJREF("spinDegree")
#define STDIIRDLG_OBJREF_ENTRY_RIPPLE   DLG_MAKE_OBJREF("entryRipple")
#define STDIIRDLG_OBJREF_ENTRY_MINATT   DLG_MAKE_OBJREF("entryMinAtt")
#define STDIIRDLG_OBJREF_SPIN_ANGLE     DLG_MAKE_OBJREF("spinAngle")
#define STDIIRDLG_OBJREF_UNIT_CUTOFF    DLG_MAKE_OBJREF("unitCutF")
#define STDIIRDLG_OBJREF_UNIT_SAMPLE    DLG_MAKE_OBJREF("unitSampleF")
#define STDIIRDLG_OBJREF_UNIT_CENTER    DLG_MAKE_OBJREF("unitCenterF")
#define STDIIRDLG_OBJREF_UNIT_BANDW     DLG_MAKE_OBJREF("unitBandwidth")


/* LOCAL VARIABLE DEFINITIONS *************************************************/


/** Array of all standard IIR filter types (in same order as the enums).
 */
static STDIIR_DLG_CHAR stdIirDlgChar[STDIIR_TYPE_SIZE] =
{   /* type,                  btn,  name,                  hasRipple, hasStopband, hasAngle */
    {STDIIR_TYPE_BUTTERWORTH, NULL, N_("Butterworth"),     FALSE, FALSE, FALSE},
    {STDIIR_TYPE_CHEBY,       NULL, N_("Chebyshev"),       TRUE, FALSE, FALSE},
    {STDIIR_TYPE_CHEBYINV,    NULL, N_("Chebyshev Inv."),  FALSE, TRUE, FALSE},
    {STDIIR_TYPE_CAUER1,      NULL, N_("Cauer (Case I)"),  TRUE, FALSE, TRUE},
    {STDIIR_TYPE_CAUER2,      NULL, N_("Cauer (Case II)"), FALSE, TRUE, TRUE},
    {STDIIR_TYPE_BESSEL,      NULL, N_("Bessel"),          FALSE, FALSE, FALSE}
}; /* stdIirDlgChar[] */


static const gboolean ftrEntryEnable[FTR_SIZE][5] =
{                  /* entryCutF, entryCenterF, entryBandwidth, checkGeometric, evenDegree */
    [FTR_NON]      = {TRUE,      FALSE,        FALSE,          FALSE,          FALSE},
    [FTR_HIGHPASS] = {FALSE,     TRUE,         FALSE,          FALSE,          FALSE},
    [FTR_BANDPASS] = {FALSE,     TRUE,         TRUE,           TRUE,           TRUE},
    [FTR_BANDSTOP] = {FALSE,     TRUE,         TRUE,           TRUE,           TRUE},
};



/* LOCAL FUNCTION DECLARATIONS ************************************************/

static void updateAllUnits (GtkWidget* topWidget, const CFG_GENERAL_SETTINGS* pPrefs);
static void filterTypeChanged (GtkRadioButton* radiobutton, gpointer user_data);
static void transformTypeChanged (GtkComboBox *combobox, gpointer user_data);


/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** Update all edit field units in design dialog from passed-in settings.
 *
 *  \param topWidget    Toplevel widget.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
static void updateAllUnits (GtkWidget* topWidget, const CFG_GENERAL_SETTINGS* pPrefs)
{
    const char* unit = pPrefs->frequUnit.name;

    gtk_label_set_text (GTK_LABEL (HOOKUP_OBJFIND (topWidget, STDIIRDLG_OBJREF_UNIT_BANDW)), unit);
    gtk_label_set_text (GTK_LABEL (HOOKUP_OBJFIND (topWidget, STDIIRDLG_OBJREF_UNIT_CENTER)), unit);
    gtk_label_set_text (GTK_LABEL (HOOKUP_OBJFIND (topWidget, STDIIRDLG_OBJREF_UNIT_SAMPLE)), unit);
    gtk_label_set_text (GTK_LABEL (HOOKUP_OBJFIND (topWidget, STDIIRDLG_OBJREF_UNIT_CUTOFF)), unit);

} /* updateAllUnits() */


/* FUNCTION *******************************************************************/
/** This function is called if the IIR filter type changes (\e toggle event
 *  from radio button).
 *
 *  \param radiobutton  Radio button which changes the state.
 *  \param user_data    User data set when the signal handler was connected. In
 *                      that case it points to the associated STDIIR_DLG_CHAR.
 *
 ******************************************************************************/
static void filterTypeChanged (GtkRadioButton* radiobutton, gpointer user_data)
{
    STDIIR_DLG_CHAR *pDesc = (STDIIR_DLG_CHAR*) user_data;

    if (gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (radiobutton)))
    {                                              /* really not de-activated */
        gtk_widget_set_sensitive (
            HOOKUP_OBJFIND (GTK_WIDGET (radiobutton),
                            STDIIRDLG_OBJREF_ENTRY_RIPPLE), pDesc->hasRipple);

        gtk_widget_set_sensitive (
            HOOKUP_OBJFIND (GTK_WIDGET (radiobutton),
                            STDIIRDLG_OBJREF_ENTRY_MINATT), pDesc->hasStopband);

        gtk_widget_set_sensitive (
            HOOKUP_OBJFIND (GTK_WIDGET (radiobutton),
                            STDIIRDLG_OBJREF_SPIN_ANGLE), pDesc->hasAngle);
    } /* if */
} /* filterTypeChanged() */



/* FUNCTION *******************************************************************/
/** This function is called if the frequency transform selection changes.
 *
 *  \param combobox     Combobox widget which determines the frequency
 *                      transformation.
 *  \param user_data    User data set when the signal handler was connected (unused).
 *
 ******************************************************************************/
static void transformTypeChanged (GtkComboBox *combobox, gpointer user_data)
{
    int i, index;
    GtkWidget *widget[4];

    GtkWidget *label = HOOKUP_OBJFIND (
        GTK_WIDGET (combobox), STDIIRDLG_OBJREF_LABEL_CENTER);

    widget[0] = HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                STDIIRDLG_OBJREF_ENTRY_CUTOFF);
    widget[1] = HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                STDIIRDLG_OBJREF_ENTRY_CENTER);
    widget[2] = HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                STDIIRDLG_OBJREF_ENTRY_BANDW);
    widget[3] = HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                STDIIRDLG_OBJREF_CHKBTN_GEOMETRIC);

    index = gtk_combo_box_get_active (combobox);

    if (index < 0)
    {
        index = 0;                     /* set any, in case nothing selected */
    } /* if */


    switch (index)
    {
        case FTR_HIGHPASS:
            gtk_label_set_markup_with_mnemonic (
                GTK_LABEL (label), STDIIRDLG_TEXT_LABEL_CUTOFF);
            break;

        case FTR_BANDPASS:
        case FTR_BANDSTOP:
            gtk_label_set_markup_with_mnemonic (
                GTK_LABEL (label), STDIIRDLG_TEXT_LABEL_CENTER);
            break;

        case FTR_NON:
        default:

            break;

    } /* switch */


    for (i = 0; i < N_ELEMENTS (ftrEntryEnable); i++)
    {
        gtk_widget_set_sensitive (widget[i], ftrEntryEnable[index][i]);
    } /* for */

} /* transformTypeChanged() */



/* EXPORTED FUNCTION DEFINITIONS **********************************************/


/* FUNCTION *******************************************************************/
/** Standard IIR filter design dialog creation function. This function is
 *  called if a standard IIR filter shall be designed.
 *
 *  \note Originally generated by \e Glade, but heavy modified (see interface.c,
 *        which isn't part of the project).
 *
 *  \param topWidget    Toplevel widget.
 *  \param boxDesignDlg GtkVBox widget, which is the container for the dialog.
 *                      The dialog must be mapped to row 1 of it.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
void stdIirDesignDlgCreate (GtkWidget *topWidget, GtkWidget *boxDesignDlg,
                            const CFG_GENERAL_SETTINGS* pPrefs)
{
    int i;
    STDIIR_TYPE type;

    GtkWidget *stdIirDesignDlgMain;
    GtkWidget *label, *frame, *box, *table;

    GSList *iirTypeRadioGroup = NULL;

    stdIirDesignDlgMain = dlgNewTable (0); /* gtk_table_new (2, 2, FALSE); */
    gtk_widget_set_valign (stdIirDesignDlgMain, GTK_ALIGN_START);
    gtk_box_pack_start (GTK_BOX (boxDesignDlg), stdIirDesignDlgMain,
                        FALSE, FALSE, 0);
    gtk_box_reorder_child (GTK_BOX (boxDesignDlg), stdIirDesignDlgMain, 1);
    HOOKUP_OBJREF (topWidget, stdIirDesignDlgMain, STDIIRDLG_OBJREF_WIDGET_MAIN);

    /* Characteristic
     */
    frame = dlgNewFrame (_("<b>Characteristic</b>"), 0);
    gtk_grid_attach (GTK_GRID (stdIirDesignDlgMain), frame, 0, 1, 1, 1);

    box = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);
    gtk_container_set_border_width (GTK_CONTAINER (box), GUI_DIALOG_BORDER_WIDTH);
    gtk_container_add (GTK_CONTAINER (frame), box);

    for (type = 0; type < STDIIR_TYPE_SIZE; type++)
    {
        stdIirDlgChar[type].btn =
            gtk_radio_button_new_with_mnemonic (
                NULL, gettext (stdIirDlgChar[type].name));

        gtk_box_pack_start (GTK_BOX (box), stdIirDlgChar[type].btn, FALSE, FALSE, 0);
        gtk_radio_button_set_group (GTK_RADIO_BUTTON (stdIirDlgChar[type].btn), iirTypeRadioGroup);
        iirTypeRadioGroup = gtk_radio_button_get_group (GTK_RADIO_BUTTON (stdIirDlgChar[type].btn));

        g_signal_connect ((gpointer) stdIirDlgChar[type].btn, "toggled",
                          G_CALLBACK (filterTypeChanged), &stdIirDlgChar[type]);
    } /* for */

    gtk_toggle_button_set_active (
        GTK_TOGGLE_BUTTON (stdIirDlgChar[STDIIR_TYPE_BUTTERWORTH].btn), TRUE);

    /* Frequency transformation
     */
    frame = dlgNewFrame (_("<b>Transform</b>"), 0);
    gtk_grid_attach (GTK_GRID (stdIirDesignDlgMain), frame, 1, 0, 1, 1);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (4, 3, FALSE); */
    gtk_container_add (GTK_CONTAINER (frame), table);

    { /* frequency transform combobox */
        static const DLG_COMBO_ATTACH comboFreqTrf =
        {
            .left = 0, .top = 0, .width = 1,
            .front = N_("_Type"),
            .tooltip = N_("Type of frequency transformation"),
            .objref = STDIIRDLG_OBJREF_COMBO_FTR,
            .num = FTR_SIZE,
            .items = {
                [FTR_NON] = N_("None"),
                [FTR_HIGHPASS] = N_("High-pass"),
                [FTR_BANDPASS] = N_("Band-pass"),
                [FTR_BANDSTOP] = N_("Band-stop") }
        };

        GtkWidget* combo = dlgNewComboOnTable (topWidget, table, &comboFreqTrf);
        gtk_combo_box_set_active (GTK_COMBO_BOX (combo), FTR_NON);

        g_signal_connect ((gpointer) combo, "changed",
                          G_CALLBACK (transformTypeChanged), NULL);
    }

    { /* bandwidth, center frequency */
        static const DLG_EDIT_ATTACH ftrEditDesc[] =
        {
            { .left = 0, .top = 1, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = STDIIRDLG_OBJREF_LABEL_CENTER,
              .tooltip = N_("Cutoff frequency (high-pass) or center "
                            "frequency (band-pass, band-stop)"),
              .objref = STDIIRDLG_OBJREF_ENTRY_CENTER,
              .hexpand = TRUE,
              .back = STDIIRDLG_OBJREF_UNIT_CENTER },
            { .left = 0, .top = 2, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("f<sub>Bandw.</sub>"),
              .tooltip = N_("Bandwidth"),
              .objref = STDIIRDLG_OBJREF_ENTRY_BANDW,
              .hexpand = TRUE,
              .back = STDIIRDLG_OBJREF_UNIT_BANDW }
        };

        for (i = 0; i < N_ELEMENTS (ftrEditDesc); ++i)
        {
            (void) dlgNewEditOnTable (topWidget, table, "", &ftrEditDesc[i]);
        } /* for */

        label = HOOKUP_OBJFIND (GTK_WIDGET (topWidget),
                                STDIIRDLG_OBJREF_LABEL_CENTER);
        gtk_label_set_markup_with_mnemonic (           /* set default value */
            GTK_LABEL (label), gettext (STDIIRDLG_TEXT_LABEL_CENTER));
    }

    { /* check button "Geometric" */
        static const DLG_CHKBTN_ATTACH chkBtnGeometricDesc =
        {
            .left = 1, .top = 3, .width = 1,
            .name = N_("_Geometric"),
            .tooltip = N_("Check this if the center frequency shall be the "
                          "geometric mean between both cutoff frequencies "
                          "(otherwise it is the arithmetic mean)."),
            .objref = STDIIRDLG_OBJREF_CHKBTN_GEOMETRIC
        };

        (void) dlgNewChkButtonOnTable (
            topWidget, table, FALSE, &chkBtnGeometricDesc);
    }

    /* Reference Lowpass
     */
    frame = dlgNewFrame (_("<b>Low-pass</b>"), 0);
    gtk_grid_attach (GTK_GRID (stdIirDesignDlgMain), frame, 0, 0, 1, 1);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (3, 3, FALSE); */
    gtk_container_add (GTK_CONTAINER (frame), table);

    { /* sample frequency, cutoff frequency */
        static const DLG_EDIT_ATTACH lpEditDesc[] =
        {
            { .left = 0, .top = 1, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("f<sub>_Sample</sub>"),
              .tooltip = N_("Sampling frequency"),
              .objref = STDIIRDLG_OBJREF_ENTRY_SAMPLE,
              .hexpand = TRUE,
              .back = STDIIRDLG_OBJREF_UNIT_SAMPLE },
            { .left = 0, .top = 2, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = STDIIRDLG_TEXT_LABEL_CUTOFF,
              .tooltip = N_("Cutoff frequency"),
              .objref = STDIIRDLG_OBJREF_ENTRY_CUTOFF,
              .hexpand = TRUE,
              .back = STDIIRDLG_OBJREF_UNIT_CUTOFF },
        };

        for (i = 0; i < N_ELEMENTS (lpEditDesc); ++i)
        {
            (void) dlgNewEditOnTable (topWidget, table, "", &lpEditDesc[i]);
        } /* for */
    }

    { /* degree spin-button */
        static const DLG_EDIT_ATTACH spinSystemOrder =
        {
            .left = 0, .top = 0,
            .front = N_("_Order"),
            .tooltip = N_("Order of filter"),
            .objref = STDIIRDLG_OBJREF_SPIN_DEGREE,
            .hexpand = FALSE,
            .back = NULL,
            .lower = FLT_DEGREE_MIN,
            .upper = FLT_DEGREE_MAX,
        };

        (void) dlgNewSpinOnTable (topWidget, table, 1, &spinSystemOrder);
    }

    /* Parameters
     */
    frame = dlgNewFrame (_("<b>Parameters</b>"), 0);
    gtk_grid_attach (GTK_GRID (stdIirDesignDlgMain), frame, 1, 1, 1, 1);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (3, 3, FALSE); */
    gtk_container_add (GTK_CONTAINER (frame), table);

    { /* passband ripple, stopband attenuation */
        static const DLG_EDIT_ATTACH paramEditDesc[] =
        {
            { .left = 0, .top = 0, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("Ripple"),
              .tooltip = N_("Passband ripple in dB"),
              .objref = STDIIRDLG_OBJREF_ENTRY_RIPPLE,
              .hexpand = TRUE,
              .back = "dB" }, /* no translation for units! */
            { .left = 0, .top = 1, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("Stop"),
              .tooltip = N_("Stopband attenuation in dB"),
              .objref = STDIIRDLG_OBJREF_ENTRY_MINATT,
              .hexpand = TRUE,
              .back = "dB" } /* no translation for units! */
        };

        for (i = 0; i < N_ELEMENTS (paramEditDesc); ++i)
        {
            gtk_widget_set_sensitive (
                dlgNewEditOnTable (topWidget, table, "", &paramEditDesc[i]),
                FALSE);
        } /* for */
    }

    { /* elliptic angle */
        static const DLG_EDIT_ATTACH spinModAngle =
        {
            .left = 0, .top = 2,
            .front = N_("Angle"),
            .tooltip = N_("Modular angle in degree"),
            .objref = STDIIRDLG_OBJREF_SPIN_ANGLE,
            .hexpand = FALSE,
            .back = "°",             /* angle unit (degree, coded as UTF-8) */
            .lower = 1,
            .upper = 89,
        };

        gtk_widget_set_sensitive (
            dlgNewSpinOnTable (topWidget, table, 45, &spinModAngle), FALSE);
    }

    /* Finalize
     */
    updateAllUnits (topWidget, pPrefs);
    gtk_widget_show_all (stdIirDesignDlgMain);

} /* stdIirDesignDlgCreate() */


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
                            const CFG_GENERAL_SETTINGS* pPrefs)
{
    updateAllUnits (topWidget, pPrefs);

    gtk_toggle_button_set_active (
        GTK_TOGGLE_BUTTON (stdIirDlgChar[pDesign->type].btn), TRUE);

    if (stdIirDlgChar[pDesign->type].hasRipple)          /* passband ripple */
    {
        dlgSetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_RIPPLE, 1.0, pDesign->ripple);
    } /* if */

    if (stdIirDlgChar[pDesign->type].hasStopband)   /* stopband attenuation */
    {
        dlgSetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_MINATT, 1.0, pDesign->minatt);
    } /* if */

    if (stdIirDlgChar[pDesign->type].hasAngle)  /* modular angle (elliptic) */
    {
        dlgSetFloat (topWidget, STDIIRDLG_OBJREF_SPIN_ANGLE, 1.0, pDesign->angle);
    } /* if */

    gtk_spin_button_set_value (                                   /* degree */
        GTK_SPIN_BUTTON (
            HOOKUP_OBJFIND (topWidget, STDIIRDLG_OBJREF_SPIN_DEGREE)),
        pDesign->order);

    dlgSetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_SAMPLE,   /* sample rate */
                 pPrefs->frequUnit.multiplier, pFilter->f0);

    gtk_combo_box_set_active (
        GTK_COMBO_BOX (
            HOOKUP_OBJFIND (topWidget, STDIIRDLG_OBJREF_COMBO_FTR)),
        pDesign->ftr.type);                                    /* transform */

    if (ftrEntryEnable[pDesign->ftr.type][0])
    {
        dlgSetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_CUTOFF,  /* f_cutoff */
                      pPrefs->frequUnit.multiplier, pDesign->cutoff);
    } /* if */

    if (ftrEntryEnable[pDesign->ftr.type][1])
    {
        dlgSetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_CENTER,  /* f_center */
                      pPrefs->frequUnit.multiplier, pDesign->ftr.fc);
    } /* if */

    if (ftrEntryEnable[pDesign->ftr.type][2])
    {
        dlgSetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_BANDW,  /* bandwidth */
                      pPrefs->frequUnit.multiplier, pDesign->ftr.bw);
    } /* if */

    if (ftrEntryEnable[pDesign->ftr.type][3])     /* geometric check button */
    {
        gtk_toggle_button_set_active (
            GTK_TOGGLE_BUTTON (
                HOOKUP_OBJFIND (topWidget, STDIIRDLG_OBJREF_CHKBTN_GEOMETRIC)),
            pDesign->ftr.flags & FTRDESIGN_FLAG_CENTER_GEOMETRIC);
    } /* if */

} /* stdIirDesignDlgPreset() */



/* FUNCTION *******************************************************************/
/** Standard IIR filter design dialog destroy function.
 *
 *  \note If the dialog is not active the function does nothing.
 *
 *  \param topWidget    Toplevel widget.
 *
 ******************************************************************************/
void stdIirDesignDlgDestroy (GtkWidget *topWidget)
{
    GtkWidget* widget = HOOKUP_OBJFIND (
        topWidget, STDIIRDLG_OBJREF_WIDGET_MAIN);

    if (widget != NULL)
    {                                                /* remove all references */
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_COMBO_FTR);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_CHKBTN_GEOMETRIC);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_ENTRY_BANDW);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_LABEL_CENTER);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_ENTRY_CENTER);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_ENTRY_CUTOFF);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_ENTRY_SAMPLE);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_SPIN_DEGREE);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_ENTRY_RIPPLE);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_ENTRY_MINATT);
        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_SPIN_ANGLE);

        HOOKUP_OBJUNREF (topWidget, NULL, STDIIRDLG_OBJREF_WIDGET_MAIN);

        gtk_widget_destroy (widget);
    } /* if */

} /* stdIirDesignDlgDestroy() */



/* FUNCTION *******************************************************************/
/** Checks whether the standard IIR filter design dialog is active or not.
 *
 *  \param topWidget    Toplevel widget.
 *
 *  \return             TRUE if the dialog is active (the main-widget of
 *                      standard IIR dialog found), else FALSE.
 ******************************************************************************/
BOOL stdIirDesignDlgActive (GtkWidget *topWidget)
{
    GtkWidget* widget = HOOKUP_OBJFIND (
        topWidget, STDIIRDLG_OBJREF_WIDGET_MAIN);

    return (widget != NULL);
} /* stdIirDesignDlgActive() */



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
                          const CFG_GENERAL_SETTINGS* pPrefs)
{
    GtkWidget *combo;
    FLTCOEFF filter;

    int err = FLTERR_FAIL_DLGMSG;
    STDIIR_DESIGN design = {STDIIR_TYPE_SIZE - 1, 0};        /* preset design */

    while ((design.type > 0) &&               /* look for active radio button */
           !gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (stdIirDlgChar[design.type].btn)))
    {
        --design.type;
    } /* while */


    combo = HOOKUP_OBJFIND (topWidget, STDIIRDLG_OBJREF_COMBO_FTR);

    if (dlgGetInt (topWidget, STDIIRDLG_OBJREF_SPIN_DEGREE, FLT_DEGREE_MIN,
                   FLT_DEGREE_MAX, &design.order) &&
        dlgGetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_SAMPLE, FLT_SAMPLE_MIN,
                     FLT_SAMPLE_MAX, pPrefs->frequUnit.multiplier, &filter.f0))
    {
        gint idx;

        if (stdIirDlgChar[design.type].hasRipple)
        {                                        /* get passband ripple in dB */
            if (!dlgGetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_RIPPLE,
                              STDIIR_RIPPLE_MIN, STDIIR_RIPPLE_MAX, 1.0,
                              &design.ripple))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */


        if (stdIirDlgChar[design.type].hasStopband)
        {                                   /* get stopband attenuation in dB */
            if (!dlgGetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_MINATT,
                              STDIIR_STOPATT_MIN, STDIIR_STOPATT_MAX, 1.0,
                              &design.minatt))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */

        if (stdIirDlgChar[design.type].hasAngle)
        {                                                /* get modular angle */
            if (!dlgGetFloat (topWidget, STDIIRDLG_OBJREF_SPIN_ANGLE,
                              STDIIR_ANGLE_MIN, STDIIR_ANGLE_MAX, 1.0,
                              &design.angle))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */


        idx = gtk_combo_box_get_active (GTK_COMBO_BOX (combo));

        if (idx < 0)
        {
            design.ftr.type = FTR_NON; /* set none, in case nothing selected */
        } /* if */
        else
        {
            design.ftr.type = idx;
        } /* else */

        if (ftrEntryEnable[design.ftr.type][4] && GSL_IS_ODD(design.order))
        {
            msgBoxError (topWidget,
                         _("Order must be even for band-pass/band-stop."));
            return FLTERR_FAIL_DLGMSG;
        }

        if (ftrEntryEnable[design.ftr.type][0]) /* lowpass cutoff frequency required? */
        {
            if (!dlgGetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_CUTOFF,
                              FLT_SAMPLE_MIN / 2, FLT_SAMPLE_MAX / 2,
                              pPrefs->frequUnit.multiplier, &design.cutoff))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */

        if (ftrEntryEnable[design.ftr.type][1]) /* center frequency required? */
        {
            if (!dlgGetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_CENTER,
                              FLT_SAMPLE_MIN / 2, FLT_SAMPLE_MAX / 2,
                              pPrefs->frequUnit.multiplier, &design.ftr.fc))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */

        if (ftrEntryEnable[design.ftr.type][2])      /* bandwidth required? */
        {
            if (!dlgGetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_BANDW,
                              FLT_SAMPLE_MIN / 2, FLT_SAMPLE_MAX / 2,
                              pPrefs->frequUnit.multiplier, &design.ftr.bw))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */

        if (ftrEntryEnable[design.ftr.type][3]) /* geometric bandwidth check button? */
        {
            if (gtk_toggle_button_get_active (
                    GTK_TOGGLE_BUTTON (
                        HOOKUP_OBJFIND (topWidget,
                                        STDIIRDLG_OBJREF_CHKBTN_GEOMETRIC))))
            {
                design.ftr.flags |= FTRDESIGN_FLAG_CENTER_GEOMETRIC;
            } /* if */
        } /* if */

        design.zAlgo = ZTR_BILINEAR;                                   /* fix */
        err = stdIirFilterGen (&design, &filter);  /* generate the IIR filter */

        if (FLTERR_TOLERABLE (err))
        {
            if (!ftrEntryEnable[design.ftr.type][0])
            {        /* show (derived) lowpass cutoff frequency on HP, BP, BS */
                dlgSetFloat (topWidget, STDIIRDLG_OBJREF_ENTRY_CUTOFF,
                              pPrefs->frequUnit.multiplier, design.cutoff);
            } /* if */

            dfcPrjSetFilter (FLTCLASS_STDIIR, &filter, (DESIGNDLG *)&design);
        } /* if */
    } /* if */

    return err;
} /* stdIirDesignDlgApply() */
