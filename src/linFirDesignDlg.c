/**
 * \file        linFirDesignDlg.c
 * \brief       Linear FIR filter dialog functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "dfcgen.h"
#include "cfgSettings.h"
#include "projectFile.h"
#include "linFirFilter.h"
#include "filterSupport.h"
#include "dialogSupport.h"
#include "msgBox.h"
#include "linFirDesignDlg.h"


/* LOCAL TYPE DECLARATIONS ****************************************************/

/** Linear FIR filter characteristic (Blackman, Kaiser, etc.)
 */
typedef struct
{
    LINFIR_TYPE type;            /**< Associated characteristic (type of FIR) */
    GtkWidget* btn;                       /**< Associated radio button widget */
    const char* name;                            /**< Radio button text (type name) */
} LINFIRDLG_CHAR;


/** Linear FIR filter DSP windows.
 */
typedef struct
{
    LINFIR_DSPWIN type;                       /**< Associated DSP window type */
    GtkWidget* btn;                       /**< Associated radio button widget */
    const char* name;                            /**< Radio button text (type name) */
} LINFIRDLG_DSPWIN;


/* LOCAL CONSTANT DEFINITIONS *************************************************/

/** Label for center frequency (default)
 */
#define LINFIRDLG_TEXT_LABEL_CENTER     N_("f<sub>Center</sub>")

/** Label for cutoff frequency
 */
#define LINFIRDLG_TEXT_LABEL_CUTOFF     N_("f<sub>Cutoff</sub>")

/* GUI object references */
#define LINFIRDLG_OBJREF_WIDGET_MAIN    DLG_MAKE_OBJREF("linFirDesignDlgMain")
#define LINFIRDLG_OBJREF_COMBO_FTR      DLG_MAKE_OBJREF("comboFtrType")
#define LINFIRDLG_OBJREF_ENTRY_BANDW    DLG_MAKE_OBJREF("entryBandwidth")
#define LINFIRDLG_OBJREF_LABEL_CENTER   DLG_MAKE_OBJREF("labelCenterF")
#define LINFIRDLG_OBJREF_CHKBTN_GEOMETRIC DLG_MAKE_OBJREF("checkGeometric")
#define LINFIRDLG_OBJREF_ENTRY_CENTER   DLG_MAKE_OBJREF("entryCenterF")
#define LINFIRDLG_OBJREF_ENTRY_CUTOFF   DLG_MAKE_OBJREF("entryCutF")
#define LINFIRDLG_OBJREF_ENTRY_SAMPLE   DLG_MAKE_OBJREF("entrySampleF")
#define LINFIRDLG_OBJREF_SPIN_DEGREE    DLG_MAKE_OBJREF("spinDegree")
#define LINFIRDLG_OBJREF_ENTRY_KAISER   DLG_MAKE_OBJREF("entryKaiser")
#define LINFIRDLG_OBJREF_UNIT_CUTOFF    DLG_MAKE_OBJREF("unitCutF")
#define LINFIRDLG_OBJREF_UNIT_SAMPLE    DLG_MAKE_OBJREF("unitSampleF")
#define LINFIRDLG_OBJREF_UNIT_CENTER    DLG_MAKE_OBJREF("unitCenterF")
#define LINFIRDLG_OBJREF_UNIT_BANDW     DLG_MAKE_OBJREF("unitBandwidth")


/* LOCAL VARIABLE DEFINITIONS *************************************************/


/** Array of all standard FIR filter types (in same order as the enums).
 */
static LINFIRDLG_CHAR linFirDlgChar[LINFIR_TYPE_SIZE] =
{   /* type, btn, name */
    [LINFIR_TYPE_RECT] = {LINFIR_TYPE_RECT,  NULL, N_("Rectangular (perfect)")},
    [LINFIR_TYPE_COS] = {LINFIR_TYPE_COS,   NULL, N_("Cosine")},
    [LINFIR_TYPE_COS2] = {LINFIR_TYPE_COS2,  NULL, N_("Squared cosine")},
    [LINFIR_TYPE_GAUSS] = {LINFIR_TYPE_GAUSS, NULL, N_("Gaussian")},
    [LINFIR_TYPE_SQR] = {LINFIR_TYPE_SQR,   NULL, N_("Squared 1st order")}
}; /* linFirDlgChar[] */


/** DSP window GtkRadioButton widgets
 */
static LINFIRDLG_DSPWIN linFirDlgWin[LINFIR_DSPWIN_SIZE] =
{ /* type, btn, name */
    [LINFIR_DSPWIN_RECT] = {LINFIR_DSPWIN_RECT, NULL, N_("None")},
    [LINFIR_DSPWIN_HAMMING] = {LINFIR_DSPWIN_HAMMING, NULL, N_("Hamming")},
    [LINFIR_DSPWIN_VANHANN] = {LINFIR_DSPWIN_VANHANN, NULL, N_("van Hann")},
    [LINFIR_DSPWIN_BLACKMAN] = {LINFIR_DSPWIN_BLACKMAN, NULL, N_("Blackman")},
    [LINFIR_DSPWIN_KAISER] = {LINFIR_DSPWIN_KAISER, NULL, N_("Kaiser")}
};


static const gboolean ftrEntryEnable[FTR_SIZE][5] =
{                  /* entryCutF, entryCenterF, entryBandwidth, checkGeometric, evenDegree */
    [FTR_NON]      = {TRUE,      FALSE,        FALSE,          FALSE,          FALSE},
    [FTR_HIGHPASS] = {FALSE,     TRUE,         FALSE,          FALSE,          TRUE},
    [FTR_BANDPASS] = {FALSE,     TRUE,         TRUE,           TRUE,           TRUE},
    [FTR_BANDSTOP] = {FALSE,     TRUE,         TRUE,           TRUE,           TRUE},
};



/* LOCAL FUNCTION DECLARATIONS ************************************************/

static void updateAllUnits (GtkWidget* topWidget, const CFG_GENERAL_PREFS* pPrefs);
static void filterWindowChanged (GtkRadioButton* radiobutton, gpointer user_data);
static void transformTypeChanged (GtkComboBox *combobox, gpointer user_data);



/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** Update all edit field units in design dialog from passed-in settings.
 *
 *  \param topWidget    Toplevel widget.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
static void updateAllUnits (GtkWidget* topWidget, const CFG_GENERAL_PREFS* pPrefs)
{
    const char* unit = pPrefs->frequUnit.name;

    gtk_label_set_text (GTK_LABEL (HOOKUP_OBJFIND (topWidget, LINFIRDLG_OBJREF_UNIT_BANDW)), unit);
    gtk_label_set_text (GTK_LABEL (HOOKUP_OBJFIND (topWidget, LINFIRDLG_OBJREF_UNIT_CENTER)), unit);
    gtk_label_set_text (GTK_LABEL (HOOKUP_OBJFIND (topWidget, LINFIRDLG_OBJREF_UNIT_SAMPLE)), unit);
    gtk_label_set_text (GTK_LABEL (HOOKUP_OBJFIND (topWidget, LINFIRDLG_OBJREF_UNIT_CUTOFF)), unit);

} /* updateAllUnits() */


/* FUNCTION *******************************************************************/
/** This function is called if the DSP window type changes (\e toggle event
 *  from radio button).
 *
 *  \param radiobutton  Radio button which changes the state.
 *  \param user_data    User data set when the signal handler was connected. In
 *                      that case it is of type LINFIR_DSPWIN.
 *
 ******************************************************************************/
static void filterWindowChanged (GtkRadioButton* radiobutton, gpointer user_data)
{
    LINFIRDLG_DSPWIN *pDspWin = (LINFIRDLG_DSPWIN *)user_data;

    if (pDspWin->type == LINFIR_DSPWIN_KAISER)
    {
        gtk_widget_set_sensitive (
            HOOKUP_OBJFIND (GTK_WIDGET (radiobutton),
                            LINFIRDLG_OBJREF_ENTRY_KAISER),
            gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (radiobutton)));
    } /* if */
} /* filterWindowChanged() */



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
        GTK_WIDGET (combobox), LINFIRDLG_OBJREF_LABEL_CENTER);

    widget[0] = HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                LINFIRDLG_OBJREF_ENTRY_CUTOFF);
    widget[1] = HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                LINFIRDLG_OBJREF_ENTRY_CENTER);
    widget[2] = HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                LINFIRDLG_OBJREF_ENTRY_BANDW);
    widget[3] = HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                LINFIRDLG_OBJREF_CHKBTN_GEOMETRIC);

    index = gtk_combo_box_get_active (combobox);

    if (index < 0)
    {
        index = 0;                     /* set any, in case nothing selected */
    } /* if */


    switch (index)
    {
        case FTR_HIGHPASS:
            gtk_label_set_markup_with_mnemonic (
                GTK_LABEL (label), gettext (LINFIRDLG_TEXT_LABEL_CUTOFF));
            break;

        case FTR_BANDPASS:
        case FTR_BANDSTOP:
            gtk_label_set_markup_with_mnemonic (
                GTK_LABEL (label), gettext (LINFIRDLG_TEXT_LABEL_CENTER));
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
/** Linear FIR filter design dialog creation function. This function is
 *  called if a linear FIR filter shall be designed.
 *
 *  \param topWidget    Toplevel widget.
 *  \param boxDesignDlg \c GtkVBox widget, which is the container for this dialog.
 *                      The dialog must be mapped to row 1 of it.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
void linFirDesignDlgCreate (GtkWidget *topWidget, GtkWidget *boxDesignDlg,
                            const CFG_GENERAL_PREFS* pPrefs)
{
    int i;
    LINFIR_TYPE type;
    LINFIR_DSPWIN win;

    GtkWidget *linFirDesignDlgMain;
    GtkWidget *label, *frame, *box, *table;

    GSList *firTypeRadioGroup = NULL;
    GSList *dspWinRadioGroup = NULL;

    linFirDesignDlgMain = dlgNewTable (0);  /* gtk_table_new (2, 2, FALSE); */
    gtk_widget_set_valign (linFirDesignDlgMain, GTK_ALIGN_START);
    gtk_box_pack_start (GTK_BOX (boxDesignDlg), linFirDesignDlgMain,
                        FALSE, FALSE, 0);
    gtk_box_reorder_child (GTK_BOX (boxDesignDlg), linFirDesignDlgMain, 1);
    HOOKUP_OBJREF (topWidget, linFirDesignDlgMain, LINFIRDLG_OBJREF_WIDGET_MAIN);

    /* Characteristic
     */
    frame = dlgNewFrame (_("<b>Characteristic</b>"), 0);
    gtk_grid_attach (GTK_GRID (linFirDesignDlgMain), frame, 0, 1, 1, 1);

    box = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);

    gtk_container_set_border_width (GTK_CONTAINER (box), GUI_DIALOG_BORDER_WIDTH);
    gtk_container_add (GTK_CONTAINER (frame), box);

    for (type = 0; type < LINFIR_TYPE_SIZE; type++)
    {
        linFirDlgChar[type].btn =
            gtk_radio_button_new_with_mnemonic (
                NULL, gettext (linFirDlgChar[type].name));

        gtk_box_pack_start (GTK_BOX (box), linFirDlgChar[type].btn, FALSE, FALSE, 0);
        gtk_radio_button_set_group (GTK_RADIO_BUTTON (linFirDlgChar[type].btn), firTypeRadioGroup);
        firTypeRadioGroup = gtk_radio_button_get_group (GTK_RADIO_BUTTON (linFirDlgChar[type].btn));
    } /* for */

    gtk_toggle_button_set_active (
        GTK_TOGGLE_BUTTON (linFirDlgChar[LINFIR_TYPE_RECT].btn), TRUE);

    /* Frequency transformation
     */
    frame = dlgNewFrame (_("<b>Transform</b>"), 0);
    gtk_grid_attach (GTK_GRID (linFirDesignDlgMain), frame, 1, 0, 1, 1);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (4, 3, FALSE); */
    gtk_container_add (GTK_CONTAINER (frame), table);

    { /* frequency transform combobox */
        static const DLG_COMBO_ATTACH comboFreqTrf =
        {
            .left = 0, .top = 0, .width = 1,
            .front = N_("_Type"),
            .tooltip = N_("Type of frequency transformation"),
            .objref = LINFIRDLG_OBJREF_COMBO_FTR,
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
              .front = LINFIRDLG_OBJREF_LABEL_CENTER,
              .tooltip = N_("Cutoff frequency (high-pass) or center "
                            "frequency (band-pass, band-stop)"),
              .objref = LINFIRDLG_OBJREF_ENTRY_CENTER,
              .hexpand = TRUE,
              .back = LINFIRDLG_OBJREF_UNIT_CENTER },
            { .left = 0, .top = 2, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("f<sub>Bandw.</sub>"),
              .tooltip = N_("Bandwidth"),
              .objref = LINFIRDLG_OBJREF_ENTRY_BANDW,
              .hexpand = TRUE,
              .back = LINFIRDLG_OBJREF_UNIT_BANDW }
        };

        for (i = 0; i < N_ELEMENTS (ftrEditDesc); ++i)
        {
            (void) dlgNewEditOnTable (topWidget, table, "", &ftrEditDesc[i]);
        } /* for */

        label = HOOKUP_OBJFIND (topWidget, LINFIRDLG_OBJREF_LABEL_CENTER);
        gtk_label_set_markup_with_mnemonic (           /* set default value */
            GTK_LABEL (label), gettext (LINFIRDLG_TEXT_LABEL_CENTER));
    }

    { /* check button "Geometric" */
        static const DLG_CHKBTN_ATTACH chkBtnGeometricDesc =
        {
            .left = 1, .top = 3, .width = 1,
            .name = N_("_Geometric"),
            .tooltip = N_("Check this if the center frequency shall be the "
                          "geometric mean between both cutoff frequencies "
                          "(otherwise it is the arithmetic mean)."),
            .objref = LINFIRDLG_OBJREF_CHKBTN_GEOMETRIC
        };

        (void) dlgNewChkButtonOnTable (
            topWidget, table, FALSE, &chkBtnGeometricDesc);
    }

    /* Reference Lowpass
     */
    frame = dlgNewFrame (_("<b>Low-pass</b>"), 0);
    gtk_grid_attach (GTK_GRID (linFirDesignDlgMain), frame, 0, 0, 1, 1);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (3, 3, FALSE); */
    gtk_container_add (GTK_CONTAINER (frame), table);

    { /* sample frequency, cutoff frequency */
        static const DLG_EDIT_ATTACH lpEditDesc[] =
        {
            { .left = 0, .top = 1, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("f<sub>_Sample</sub>"),
              .tooltip = N_("Sampling frequency"),
              .objref = LINFIRDLG_OBJREF_ENTRY_SAMPLE,
              .hexpand = TRUE,
              .back = LINFIRDLG_OBJREF_UNIT_SAMPLE },
            { .left = 0, .top = 2, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = LINFIRDLG_TEXT_LABEL_CUTOFF,
              .tooltip = N_("Cutoff frequency"),
              .objref = LINFIRDLG_OBJREF_ENTRY_CUTOFF,
              .hexpand = TRUE,
              .back = LINFIRDLG_OBJREF_UNIT_CUTOFF },
        };

        for (i = 0; i < N_ELEMENTS(lpEditDesc); ++i)
        {
            (void) dlgNewEditOnTable (topWidget, table, "", &lpEditDesc[i]);
        } /* for */
    }

    { /* Degree spin-button */
        static const DLG_EDIT_ATTACH spinSystemOrder =
        {
            .left = 0, .top = 0,
            .front = N_("_Order"),
            .tooltip = N_("Order of filter"),
            .objref = LINFIRDLG_OBJREF_SPIN_DEGREE,
            .hexpand = FALSE,
            .back = NULL,
            .lower = FLT_DEGREE_MIN,
            .upper = FLT_DEGREE_MAX,
        };

        (void) dlgNewSpinOnTable (topWidget, table, 1, &spinSystemOrder);
    }

    /* Windowing Functions
     */
    frame = dlgNewFrame (_("<b>Window</b>"), 0);
    gtk_grid_attach (GTK_GRID (linFirDesignDlgMain), frame, 1, 1, 1, 1);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (5, 3, FALSE); */
    gtk_container_add (GTK_CONTAINER (frame), table);

    for (win = 0; win < LINFIR_DSPWIN_SIZE; win++)
    {
        linFirDlgWin[win].btn =
            gtk_radio_button_new_with_mnemonic (
                NULL, gettext (linFirDlgWin[win].name));

        gtk_grid_attach (GTK_GRID (table), linFirDlgWin[win].btn,
                         0, win, (win == LINFIR_DSPWIN_KAISER)? 1 : 2, 1);
        gtk_radio_button_set_group (GTK_RADIO_BUTTON (linFirDlgWin[win].btn), dspWinRadioGroup);
        dspWinRadioGroup = gtk_radio_button_get_group (GTK_RADIO_BUTTON (linFirDlgWin[win].btn));
        g_signal_connect ((gpointer) linFirDlgWin[win].btn, "toggled",
                          G_CALLBACK (filterWindowChanged), &linFirDlgWin[win]);
    } /* for */

    gtk_toggle_button_set_active (
        GTK_TOGGLE_BUTTON (linFirDlgWin[LINFIR_DSPWIN_RECT].btn), TRUE);

    { /* Kaiser window parameter α */
        static const DLG_EDIT_ATTACH winEditDesc =
        {
            .left = 1, .top = 4, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
            .front = N_("α="),
            .tooltip = N_("Parameter of Kaiser window (in range 2..10)"),
            .objref = LINFIRDLG_OBJREF_ENTRY_KAISER,
            .hexpand = FALSE,
            .back = NULL,
        };

        gtk_widget_set_sensitive (
            dlgNewEditOnTable (topWidget, table, "", &winEditDesc), FALSE);
    }

    /* Finalize
     */
    updateAllUnits (topWidget, pPrefs);
    gtk_widget_show_all (linFirDesignDlgMain);

} /* linFirDesignDlgCreate() */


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
                            const CFG_GENERAL_PREFS* pPrefs)
{
    updateAllUnits (topWidget, pPrefs);

    gtk_toggle_button_set_active (
        GTK_TOGGLE_BUTTON (linFirDlgChar[pDesign->type].btn), TRUE);

    gtk_toggle_button_set_active (
        GTK_TOGGLE_BUTTON (linFirDlgWin[pDesign->dspwin].btn), TRUE);

    if (pDesign->dspwin == LINFIR_DSPWIN_KAISER)
    {                                                       /* Kaiser alpha */
        dlgSetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_KAISER, 1.0,
                     pDesign->winparm);
    } /* if */

    gtk_spin_button_set_value (
        GTK_SPIN_BUTTON (HOOKUP_OBJFIND (topWidget,
                                         LINFIRDLG_OBJREF_SPIN_DEGREE)),
        pDesign->order);                                          /* degree */

    dlgSetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_SAMPLE,   /* sample rate */
                 pPrefs->frequUnit.multiplier, pFilter->f0);

    gtk_combo_box_set_active (
        GTK_COMBO_BOX (HOOKUP_OBJFIND (topWidget,
                                       LINFIRDLG_OBJREF_COMBO_FTR)),
        pDesign->ftr.type);                          /* frequency transform */

    if (ftrEntryEnable[pDesign->ftr.type][0])
    {
        dlgSetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_CUTOFF,  /* f_cutoff */
                      pPrefs->frequUnit.multiplier, pDesign->cutoff);
    } /* if */

    if (ftrEntryEnable[pDesign->ftr.type][1])
    {
        dlgSetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_CENTER, /* f_center */
                      pPrefs->frequUnit.multiplier, pDesign->ftr.fc);
    } /* if */

    if (ftrEntryEnable[pDesign->ftr.type][2])
    {
        dlgSetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_BANDW,  /* bandwidth */
                      pPrefs->frequUnit.multiplier, pDesign->ftr.bw);
    } /* if */

    if (ftrEntryEnable[pDesign->ftr.type][3])     /* geometric check button */
    {
        gtk_toggle_button_set_active (
            GTK_TOGGLE_BUTTON (
                HOOKUP_OBJFIND (topWidget,
                                LINFIRDLG_OBJREF_CHKBTN_GEOMETRIC)),
            pDesign->ftr.flags & FTRDESIGN_FLAG_CENTER_GEOMETRIC);
    } /* if */

} /* linFirDesignDlgPreset() */



/* FUNCTION *******************************************************************/
/** Linear FIR filter design dialog destroy function.
 *
 *  \note If the dialog is not active the function does nothing.
 *
 *  \param topWidget    Toplevel widget.
 *
 ******************************************************************************/
void linFirDesignDlgDestroy (GtkWidget *topWidget)
{
    GtkWidget* widget = HOOKUP_OBJFIND (
        topWidget, LINFIRDLG_OBJREF_WIDGET_MAIN);

    if (widget != NULL)
    {                                                /* remove all references */
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_COMBO_FTR);
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_CHKBTN_GEOMETRIC);
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_ENTRY_BANDW);
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_LABEL_CENTER);
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_ENTRY_CENTER);
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_ENTRY_CUTOFF);
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_ENTRY_SAMPLE);
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_SPIN_DEGREE);
        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_ENTRY_KAISER);

        HOOKUP_OBJUNREF (topWidget, NULL, LINFIRDLG_OBJREF_WIDGET_MAIN);

        gtk_widget_destroy (widget);
    } /* if */

} /* linFirDesignDlgDestroy() */



/* FUNCTION *******************************************************************/
/** Checks whether the linear FIR filter design dialog is active or not.
 *
 *  \param topWidget    Toplevel widget.
 *
 *  \return             TRUE if the dialog is active (the main-widget of
 *                      linear FIR dialog found), else FALSE.
 ******************************************************************************/
BOOL linFirDesignDlgActive (GtkWidget *topWidget)
{
    GtkWidget* widget = HOOKUP_OBJFIND (
        topWidget, LINFIRDLG_OBJREF_WIDGET_MAIN);

    return (widget != NULL);
} /* linFirDesignDlgActive() */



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
                          const CFG_GENERAL_PREFS* pPrefs)
{
    GtkWidget *combo;
    FLTCOEFF filter;

    int err = FLTERR_FAIL_DLGMSG;
    LINFIR_DESIGN design = {LINFIR_TYPE_SIZE - 1, 0};        /* preset design */

    while ((design.type > 0) &&  /* search active characteristic radio button */
           !gtk_toggle_button_get_active (
               GTK_TOGGLE_BUTTON(linFirDlgChar[design.type].btn)))
    {
        --design.type;
    } /* while */


    design.dspwin = LINFIR_DSPWIN_SIZE - 1;

    while ((design.dspwin > 0) &&    /* search active DSP window radio button */
           !gtk_toggle_button_get_active (
               GTK_TOGGLE_BUTTON(linFirDlgWin[design.dspwin].btn)))
    {
        --design.dspwin;
    } /* while */

    combo = HOOKUP_OBJFIND (topWidget, LINFIRDLG_OBJREF_COMBO_FTR);

    if (dlgGetInt (topWidget, LINFIRDLG_OBJREF_SPIN_DEGREE, FLT_DEGREE_MIN,
                   FLT_DEGREE_MAX, &design.order) &&
        dlgGetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_SAMPLE, FLT_SAMPLE_MIN,
                     FLT_SAMPLE_MAX, pPrefs->frequUnit.multiplier, &filter.f0))
    {
        gint idx = gtk_combo_box_get_active (GTK_COMBO_BOX (combo));

        if (idx < 0)
        {
            design.ftr.type = FTR_NON;  /* set none, in case nothing selected */
        } /* if */
        else
        {
            design.ftr.type = idx;
        } /* else */

        if (ftrEntryEnable[design.ftr.type][4] && GSL_IS_ODD(design.order))
        {
            msgBoxError (topWidget,
                         _("Order must be even for frequency transformation."));
            return FLTERR_FAIL_DLGMSG;
        } /* if */

        if (ftrEntryEnable[design.ftr.type][0]) /* lowpass cutoff frequency required? */
        {
            if (!dlgGetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_CUTOFF,
                              FLT_SAMPLE_MIN / 2, FLT_SAMPLE_MAX / 2,
                              pPrefs->frequUnit.multiplier, &design.cutoff))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */

        if (ftrEntryEnable[design.ftr.type][1]) /* center frequency required? */
        {
            if (!dlgGetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_CENTER,
                              FLT_SAMPLE_MIN / 2, FLT_SAMPLE_MAX / 2,
                              pPrefs->frequUnit.multiplier, &design.ftr.fc))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */

        if (ftrEntryEnable[design.ftr.type][2])      /* bandwidth required? */
        {
            if (!dlgGetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_BANDW,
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
                                        LINFIRDLG_OBJREF_CHKBTN_GEOMETRIC))))
            {
                design.ftr.flags |= FTRDESIGN_FLAG_CENTER_GEOMETRIC;
            } /* if */
        } /* if */

        if (design.dspwin == LINFIR_DSPWIN_KAISER)
        {
            if (!dlgGetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_KAISER,
                              2.0, 10.0, 1.0, &design.winparm))
            {
                return FLTERR_FAIL_DLGMSG;
            } /* if */
        } /* if */

        err = linFirFilterGen (&design, &filter);  /* generate the FIR filter */

        if (FLTERR_TOLERABLE (err))
        {
            if (!ftrEntryEnable[design.ftr.type][0])
            {        /* show (derived) lowpass cutoff frequency on HP, BP, BS */
                dlgSetFloat (topWidget, LINFIRDLG_OBJREF_ENTRY_CUTOFF,
                              pPrefs->frequUnit.multiplier, design.cutoff);
            } /* if */

            dfcPrjSetFilter (FLTCLASS_LINFIR, &filter, (DESIGNDLG *)&design);
        } /* if */
    } /* if */

    return err;
} /* linFirDesignDlgApply() */
