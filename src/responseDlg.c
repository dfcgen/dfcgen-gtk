/**
 * \file        responseDlg.c
 * \brief       Response settings/properties dialog.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES **************************************************************/

#include "dialogSupport.h"
#include "msgBox.h"
#include "responseDlg.h"
#include "responseWin.h"

#include <errno.h>
#include <string.h> /* memcpy() */


/* LOCAL CONSTANT DEFINITIONS *************************************************/

#define RESPONSEDLG_OBJREF_ENTRY_STARTX DLG_MAKE_OBJREF("entryStartX")
#define RESPONSEDLG_OBJREF_ENTRY_STOPX  DLG_MAKE_OBJREF("entryStopX")
#define RESPONSEDLG_OBJREF_CHKBTN_LOGX  DLG_MAKE_OBJREF("checkLogX")
#define RESPONSEDLG_OBJREF_CHKBTN_GRIDX DLG_MAKE_OBJREF("checkGridX")
#define RESPONSEDLG_OBJREF_APPLY_ALLX   DLG_MAKE_OBJREF("checkAllAxis")
#define RESPONSEDLG_OBJREF_SPIN_SAMPLES DLG_MAKE_OBJREF("spinSamples")
#define RESPONSEDLG_OBJREF_ENTRY_STARTY DLG_MAKE_OBJREF("entryStartY")
#define RESPONSEDLG_OBJREF_ENTRY_STOPY  DLG_MAKE_OBJREF("entryStopY")
#define RESPONSEDLG_OBJREF_CHKBTN_LOGY  DLG_MAKE_OBJREF("checkLogY")
#define RESPONSEDLG_OBJREF_CHKBTN_GRIDY DLG_MAKE_OBJREF("checkGridY")
#define RESPONSEDLG_OBJREF_CHKBTN_AUTOSCALE DLG_MAKE_OBJREF("checkAutoscale")
#define RESPONSEDLG_OBJREF_COMBO_GRAPH  DLG_MAKE_OBJREF("comboGraphStyle")
#define RESPONSEDLG_OBJREF_COMBO_COLOR  DLG_MAKE_OBJREF("comboColorStyle")
#define RESPONSEDLG_OBJREF_COLOR_SELECT DLG_MAKE_OBJREF("colorSelect")


/* LOCAL VARIABLE DEFINITIONS *************************************************/

static GdkRGBA responseDlgColorVals[PLOT_COLOR_SIZE]; /**< Colors (modified in dialog) */
static PLOT_COLOR responseDlgColorItem; /**< Curently selected color item (labels, graph, etc.) */


/* LOCAL FUNCTION DECLARATIONS ************************************************/

static void setFloatEntryByUnit (GtkWidget* topWidget, const char *name,
                                 const PLOT_UNIT *pUnit, double value);
static void autoScalingChanged (GtkCheckButton* button, gpointer user_data);
static void applyStyleColor (GtkComboBox *combobox, GtkColorChooser *colorsel);
static void colorItemChanged (GtkComboBox *combobox, gpointer user_data);
static void colorChooserApply (GtkColorChooser *colorsel, gpointer user_data);
static int getPlotAxisValues (GtkWidget* topWidget, const char *widgets[],
                              double vmin, double vmax, PLOT_AXIS *pAxis);



/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** Sets a float/double value into a \c GtkEntry dialog widget.
 *
 *  \param topWidget    Toplevel widget.
 *  \param name         Name of text entry widget (as set by HOOKUP_OBJREF).
 *  \param pUnit        Pointer to unit descriptor (may be NULL).
 *  \param value        The double value to set.
 *
 ******************************************************************************/
static void setFloatEntryByUnit (GtkWidget* topWidget, const char *name,
                                 const PLOT_UNIT *pUnit, double value)
{
    double multiplier = 1.0;

    if (pUnit != NULL)
    {
        multiplier = pUnit->multiplier;
    } /* if */

    dlgSetFloat (topWidget, name, multiplier, value);
} /* setFloatEntryByUnit() */


/* FUNCTION *******************************************************************/
/** Fetches axis data from response dialog.
 *
 *  \param topWidget    Toplevel widget.
 *  \param widgets      Array of size 4 with widget names associated with:
 *                      - index 0: \e Start value entry field.
 *                      - index 1: \e Stop value entry field.
 *                      - index 2: \e Logarithmic check button.
 *                      - index 3: \e Grid check button.
 *  \param vmin         Minimum allowed value (after applying \p pAxis->pUnit->multiplier).
 *  \param vmax         Maximum allowed value (after applying \p pAxis->pUnit->multiplier).
 *  \param pAxis        Pointer to associated, updated axis data (overwritten
 *                      on error).
 *
 *  \return             0 on success, else an error code from errno.h or
 *                      gsl_error.h.
 ******************************************************************************/
static int getPlotAxisValues (GtkWidget* topWidget, const char *widgets[],
                              double vmin, double vmax, PLOT_AXIS *pAxis)
{
    double multiplier = 1.0;
    int err = 0;

    pAxis->flags &= ~(PLOT_AXIS_FLAG_LOG | PLOT_AXIS_FLAG_GRID);

    if (gtk_toggle_button_get_active (
            GTK_TOGGLE_BUTTON (HOOKUP_OBJFIND (topWidget, widgets[2]))))
    {
        pAxis->flags |= PLOT_AXIS_FLAG_LOG;

        if (vmin < PLOT_TOLERANCE)
        {
            vmin = PLOT_TOLERANCE;
        } /* if */
    } /* if */

    if (gtk_toggle_button_get_active (
            GTK_TOGGLE_BUTTON (HOOKUP_OBJFIND (topWidget, widgets[3]))))
    {
        pAxis->flags |= PLOT_AXIS_FLAG_GRID;
    } /* if */


    if (!(pAxis->flags & PLOT_AXIS_FLAG_AUTO))
    {
        if (pAxis->pUnit != NULL)
        {
            multiplier = pAxis->pUnit->multiplier;
        } /* if */

        if (dlgGetFloat (topWidget, widgets[0], vmin, vmax, multiplier,
                         &pAxis->start) &&
            dlgGetFloat (topWidget, widgets[1], vmin, vmax, multiplier,
                         &pAxis->stop))
        {
            err = cairoPlotChkRange (pAxis);

            if (err != 0)                                  /* range not okay? */
            {
                msgBoxError (topWidget,
                             _("Range (start, stop) for axis '%s' is invalid."),
                             pAxis->name);
            } /* if */
        } /* if */
        else
        {
            err = ERANGE;
        } /* if */
    } /* if */

    return err;
} /* getPlotAxisValues() */



/* FUNCTION *******************************************************************/
/** This function is called if the \e Autoscaling check button changes its
 *  state.
 *
 *  \param button       Autoscaling check button which changes the state.
 *  \param user_data    Unused.
 *
 ******************************************************************************/
static void autoScalingChanged (GtkCheckButton* button, gpointer user_data)
{
    gboolean sensitive = !gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (button));

    gtk_widget_set_sensitive (HOOKUP_OBJFIND (GTK_WIDGET (button),
                                              RESPONSEDLG_OBJREF_ENTRY_STARTY),
                              sensitive);
    gtk_widget_set_sensitive (HOOKUP_OBJFIND (GTK_WIDGET (button),
                                              RESPONSEDLG_OBJREF_ENTRY_STOPY),
                              sensitive);
} /* autoScalingChanged() */


/* FUNCTION *******************************************************************/
/** Appply currently selected color.
 *
 *  \param combobox     Combobox widget which identifies the item.
 *  \param colorsel     \c GtkColorChooser widget.
 *
 ******************************************************************************/
static void applyStyleColor (GtkComboBox *combobox, GtkColorChooser *colorsel)
{
    int idx = gtk_combo_box_get_active (combobox);

    if (idx < 0)
    {
        idx = 0;                        /* set any, in case nothing selected */
    } /* if */

    gtk_color_chooser_get_rgba (
        colorsel, &responseDlgColorVals[responseDlgColorItem]);
    responseDlgColorItem = idx;           /* remind last selected color item */
    gtk_color_chooser_set_rgba (colorsel, &responseDlgColorVals[idx]);

} /* applyStyleColor() */


/* FUNCTION *******************************************************************/
/** This function is called if the color item \c GtkComboBox selection changes.
 *
 *  \param combobox     Combobox widget which determines the color selection.
 *  \param user_data    User data set when the signal handler was connected (unused).
 *
 ******************************************************************************/
static void colorItemChanged (GtkComboBox *combobox, gpointer user_data)
{
    applyStyleColor (combobox,
                     GTK_COLOR_CHOOSER (
                         HOOKUP_OBJFIND (GTK_WIDGET (combobox),
                                         RESPONSEDLG_OBJREF_COLOR_SELECT)));
} /* colorItemChanged() */


/* FUNCTION *******************************************************************/
/** This function is called if the selected color in \c GtkColorChooser has been applied.
 *
 *  \param colorsel     \c GtkColorChooser widget.
 *  \param user_data    User data set when the signal handler was connected (unused).
 *
 ******************************************************************************/
static void colorChooserApply (GtkColorChooser *colorsel, gpointer user_data)
{
    applyStyleColor (
        GTK_COMBO_BOX (
            HOOKUP_OBJFIND (GTK_WIDGET (colorsel),
                            RESPONSEDLG_OBJREF_COMBO_COLOR)),
        colorsel);
} /* colorChooserApply() */


/* EXPORTED FUNCTION DEFINITIONS **********************************************/


/* FUNCTION *******************************************************************/
/** Creates the properties dialog for a response plot.
 *
 *  \attention          If anyone changes the enums PLOT_STYLE or PLOT_COLOR
 *                      from cairoPlot.h then the calls into
 *                      gtk_combo_box_text_append_text() must be adopted.
 *
 *  \param topWidget    Top widget.
 *  \param pDiag        Pointer to current plot configuration (for preset).
 *
 *  \return             Dialog widget.
 ******************************************************************************/
GtkWidget* responseDlgCreate (GtkWidget *topWidget, PLOT_DIAG *pDiag)
{
    int i;
    GtkWidget *widget, *label, *combo, *vbox, *hbox, *frame, *table, *colorSel;
    char *axisName;

    GtkWidget *dialog = dlgNewDialog (topWidget, _("Response Plot Preferences"));
    gtk_window_set_icon_name (GTK_WINDOW (dialog), GUI_ICON_IMAGE_PREFS);
    vbox = gtk_dialog_get_content_area (GTK_DIALOG (dialog));

    /* x- and y-side of dialog */
    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, GUI_DIALOG_CHILD_HSPACING);
    gtk_box_set_homogeneous (GTK_BOX (hbox), TRUE);
    gtk_box_pack_start (GTK_BOX (vbox), hbox, FALSE, FALSE, 0);

    /* x-axis */
    axisName = g_strdup_printf (_("<b>Axis: %s</b>"),
                                gettext (pDiag->x.name));
    frame = dlgNewFrame (axisName, 0);
    g_free (axisName);
    gtk_box_pack_start (GTK_BOX (hbox), frame, TRUE, TRUE, 0);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (5, 3, FALSE); */
    gtk_container_add (GTK_CONTAINER (frame), table);

    { /* x-axis Start/Stop edit fields */
        static DLG_EDIT_ATTACH xAxisEditDesc[] =
        {
            { .left = 0, .top = 0, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("Start"),
              .tooltip = N_("Start of x-axis interval"),
              .objref = RESPONSEDLG_OBJREF_ENTRY_STARTX,
              .hexpand = TRUE,
              .back = NULL }, /* overwritten before calling dlgNewEditOnTable() */
            { .left = 0, .top = 1, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("Stop"),
              .tooltip = N_("End of x-axis interval"),
              .objref = RESPONSEDLG_OBJREF_ENTRY_STOPX,
              .hexpand = TRUE,
              .back = NULL } /* overwritten before calling dlgNewEditOnTable() */
        };

        GtkWidget* entry[N_ELEMENTS (xAxisEditDesc)];

        if (pDiag->x.pUnit != NULL)
        {
            xAxisEditDesc[0].back = pDiag->x.pUnit->name;
            xAxisEditDesc[1].back = pDiag->x.pUnit->name;
        } /* if */
        else
        {
            xAxisEditDesc[0].back = NULL;
            xAxisEditDesc[1].back = NULL;
        } /* else */

        for (i = 0; i < N_ELEMENTS (xAxisEditDesc); ++i)
        {
            entry[i] = dlgNewEditOnTable (dialog, table, "", &xAxisEditDesc[i]);
        } /* for */

        setFloatEntryByUnit (dialog, RESPONSEDLG_OBJREF_ENTRY_STARTX,
                             pDiag->x.pUnit, pDiag->x.start);
        setFloatEntryByUnit (dialog, RESPONSEDLG_OBJREF_ENTRY_STOPX,
                             pDiag->x.pUnit, pDiag->x.stop);
        gtk_widget_grab_focus (entry[0]);    /* set focus to pDiag->x.start */
    }

    { /* check buttons */
        static const DLG_CHKBTN_ATTACH chkBtnAxisDesc[] =
        {
            {
                .left = 1, .top = 2, .width = 2,
                .name = N_("Logarithmic"),
                .tooltip = N_("Use logarithmic axis scaling (if possible)"),
                .objref = RESPONSEDLG_OBJREF_CHKBTN_LOGX
            },
            {
                .left = 1, .top = 3, .width = 2,
                .name = N_("Grid lines"),
                .tooltip = N_("Show grid lines for this axis"),
                .objref = RESPONSEDLG_OBJREF_CHKBTN_GRIDX
            },
            {
                .left = 1, .top = 4, .width = 2,
                .name = N_("For all compat. axes"),
                .tooltip = N_("Apply x-axis settings to all axes with "
                              "same name, in every response plot window"),
                .objref = RESPONSEDLG_OBJREF_APPLY_ALLX
            }
        };

        gboolean active[N_ELEMENTS (chkBtnAxisDesc)] =
        {
            pDiag->x.flags & PLOT_AXIS_FLAG_LOG,
            pDiag->x.flags & PLOT_AXIS_FLAG_GRID,
            FALSE
        };

        for (i = 0; i < N_ELEMENTS (chkBtnAxisDesc); ++i)
        {
            (void) dlgNewChkButtonOnTable (
                dialog, table, active[i], &chkBtnAxisDesc[i]);
        } /* for */
    }

    /* y-axis */
    axisName = g_strdup_printf (_("<b>Axis: %s</b>"),
                                gettext (pDiag->y.name));
    frame = dlgNewFrame (axisName, 0);
    g_free (axisName);
    gtk_box_pack_start (GTK_BOX (hbox), frame, TRUE, TRUE, 0);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (5, 3, FALSE); */
    gtk_container_add (GTK_CONTAINER (frame), table);

    { /* y-axis Start/Stop edit fields */
        static DLG_EDIT_ATTACH yAxisEditDesc[] =
        {
            { .left = 0, .top = 0, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("Start"),
              .tooltip = N_("Start of y-axis interval"),
              .objref = RESPONSEDLG_OBJREF_ENTRY_STARTY,
              .hexpand = TRUE,
              .back = NULL }, /* overwritten before calling dlgNewEditOnTable() */
            { .left = 0, .top = 1, .chwidth = GUI_ENTRY_FLOAT_WIDTH,
              .front = N_("Stop"),
              .tooltip = N_("End of y-axis interval"),
              .objref = RESPONSEDLG_OBJREF_ENTRY_STOPY,
              .hexpand = TRUE,
              .back = NULL } /* overwritten before calling dlgNewEditOnTable() */
        };

        GtkWidget* entry[N_ELEMENTS (yAxisEditDesc)];

        if (pDiag->y.pUnit != NULL)
        {
            yAxisEditDesc[0].back = pDiag->y.pUnit->name;
            yAxisEditDesc[1].back = pDiag->y.pUnit->name;
        } /* if */
        else
        {
            yAxisEditDesc[0].back = NULL;
            yAxisEditDesc[1].back = NULL;
        } /* else */

        for (i = 0; i < N_ELEMENTS (yAxisEditDesc); ++i)
        {
            entry[i] = dlgNewEditOnTable (dialog, table, "", &yAxisEditDesc[i]);
        } /* for */

        setFloatEntryByUnit (dialog, RESPONSEDLG_OBJREF_ENTRY_STARTY,
                             pDiag->y.pUnit, pDiag->y.start);
        setFloatEntryByUnit (dialog, RESPONSEDLG_OBJREF_ENTRY_STOPY,
                             pDiag->y.pUnit, pDiag->y.stop);

        for (i = 0; i < N_ELEMENTS (entry); ++i)
        {
            gtk_widget_set_sensitive (entry[i], !(pDiag->y.flags & PLOT_AXIS_FLAG_AUTO));
        } /* for */
    }

    { /* check buttons */
        static const DLG_CHKBTN_ATTACH chkBtnAxisDesc[] =
        {
            {
                .left = 1, .top = 2, .width = 2,
                .name = N_("Logarithmic"),
                .tooltip = N_("Use logarithmic axis scaling (if possible)"),
                .objref = RESPONSEDLG_OBJREF_CHKBTN_LOGY
            },
            {
                .left = 1, .top = 3, .width = 2,
                .name = N_("Grid lines"),
                .tooltip = N_("Show grid lines for this axis"),
                .objref = RESPONSEDLG_OBJREF_CHKBTN_GRIDY
            },
            {   /* NOTE: must be the last element in array! */
                .left = 1, .top = 4, .width = 2,
                .name = N_("Autoscaling"),
                .tooltip = N_("Autoscaling of y-axis with respect to "
                              "minimum and maximum values in interval"),
                .objref = RESPONSEDLG_OBJREF_CHKBTN_AUTOSCALE
            }
        };

        gboolean active[N_ELEMENTS (chkBtnAxisDesc)] =
        {
            pDiag->y.flags & PLOT_AXIS_FLAG_LOG,
            pDiag->y.flags & PLOT_AXIS_FLAG_GRID,
            pDiag->y.flags & PLOT_AXIS_FLAG_AUTO
        };

        for (i = 0; i < N_ELEMENTS (chkBtnAxisDesc); ++i)
        {
            widget = dlgNewChkButtonOnTable (
                dialog, table, active[i], &chkBtnAxisDesc[i]);
        } /* for */

        g_signal_connect (widget, "toggled", G_CALLBACK (autoScalingChanged), NULL);
    }

    /* both axis (common) settings */
    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH);
    gtk_box_pack_start (GTK_BOX (vbox), table, FALSE, FALSE, 0);

    { /* spin button "Samples" */
        static const DLG_EDIT_ATTACH spinNumSamples =
        {
            .left = 0, .top = 0, .hexpand = FALSE,
            .front = N_("Samples"),
            .tooltip = N_("The number of samples to be used (0 = all)"),
            .objref = RESPONSEDLG_OBJREF_SPIN_SAMPLES,
            .hexpand = FALSE,
            .back = NULL,
            .lower = 0,
            .upper = RESPONSEDLG_SPIN_MAX,
        };

        if (pDiag->initFunc == NULL)
        {
            (void) dlgNewSpinOnTable (dialog, table, pDiag->num, &spinNumSamples);
        } /* if */
        else
        {
            widget = dlgNewSpinOnTable (dialog, table, 0, &spinNumSamples);
            gtk_widget_set_sensitive (widget, FALSE);
        } /* else */
    }

    /* Style settings
     */
    widget = gtk_expander_new (NULL);                     /* style expander */
    gtk_box_pack_start (GTK_BOX (vbox), widget, FALSE, FALSE, 0);
    label = dlgNewLabel (_("<b>Style</b>"), GTK_ALIGN_FILL, NULL);
    gtk_expander_set_label_widget (GTK_EXPANDER (widget), label);

    vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);
    gtk_container_set_border_width (GTK_CONTAINER (vbox), GUI_DIALOG_BORDER_WIDTH);
    gtk_container_add (GTK_CONTAINER (widget), vbox);

    table = dlgNewTable (0);                /* gtk_table_new (2, 3, FALSE); */
    gtk_box_pack_start (GTK_BOX (vbox), table, FALSE, FALSE, 0);

    responseDlgColorItem = 0;                         /* color item selection */
    memcpy (responseDlgColorVals, pDiag->colors, sizeof (responseDlgColorVals));

    colorSel = gtk_color_chooser_widget_new ();
    gtk_box_pack_start (GTK_BOX (vbox), colorSel, FALSE, FALSE, 0);
    gtk_color_chooser_set_use_alpha (GTK_COLOR_CHOOSER (colorSel), FALSE);
    gtk_color_chooser_set_rgba (GTK_COLOR_CHOOSER (colorSel), responseDlgColorVals);
    HOOKUP_OBJREF (dialog, colorSel, RESPONSEDLG_OBJREF_COLOR_SELECT);
    g_signal_connect (colorSel, "color-activated", G_CALLBACK (colorChooserApply), NULL);

    { /* graph style */
        static const DLG_COMBO_ATTACH comboStyleGraph =
        {
            .left = 0, .top = 0, .width = 1,
            .front = N_("Graph"),
            .tooltip = N_("Style of graph"),
            .objref = RESPONSEDLG_OBJREF_COMBO_GRAPH,
            .num = PLOT_STYLE_SIZE,
            .items = {
                [PLOT_STYLE_LINE_ONLY] = N_("Line (continuous)"),
                [PLOT_STYLE_CIRCLE_ONLY] = N_("Circle (discrete)"),
                [PLOT_STYLE_CIRCLE_SAMPLE] = N_("Samples (discrete)"),
                [PLOT_STYLE_CROSS_ONLY] = N_("Cross (discrete)"),
                [PLOT_STYLE_BOX_ONLY] = N_("Box (discrete)") }
        };

        combo = dlgNewComboOnTable (dialog, table, &comboStyleGraph);
        gtk_combo_box_set_active (GTK_COMBO_BOX (combo), pDiag->style);
    }

    { /* color style */
        static const DLG_COMBO_ATTACH comboStyleColor =
        {
            .left = 0, .top = 1, .width = 1,
            .front = N_("Color"),
            .tooltip = N_("Choose the color item to be changed, then modify the color"),
            .objref = RESPONSEDLG_OBJREF_COMBO_COLOR,
            .num = 5,
            .items = {
                [PLOT_COLOR_LABELS] = N_("Labels"),
                [PLOT_COLOR_GRID] = N_("Grid"),
                [PLOT_COLOR_GRAPH] = N_("Graph"),
                [PLOT_COLOR_BOX] = N_("Box"),
                [PLOT_COLOR_AXIS_NAME] = N_("Units") }
        };

        combo = dlgNewComboOnTable (dialog, table, &comboStyleColor);
        gtk_combo_box_set_active (GTK_COMBO_BOX (combo), 0);
        g_signal_connect (combo, "changed", G_CALLBACK (colorItemChanged), NULL);
    }

    { /* action area (buttons) */
        static const DLG_ACTION_BTN actions[] =
        {
#if PACKAGE_HELP_ENABLE
            {GUI_BUTTON_LABEL_HELP_MSGID, GUI_BUTTON_IMAGE_HELP, GTK_RESPONSE_HELP},
#endif /* PACKAGE_HELP_ENABLE */
            {GUI_BUTTON_LABEL_CANCEL_MSGID, GUI_BUTTON_IMAGE_CANCEL, GTK_RESPONSE_CANCEL},
            {GUI_BUTTON_LABEL_APPLY_MSGID, GUI_BUTTON_IMAGE_APPLY, GTK_RESPONSE_APPLY},
            {GUI_BUTTON_LABEL_OK_MSGID, GUI_BUTTON_IMAGE_OK, GTK_RESPONSE_OK}
        };

        dlgAddActionButtons (dialog, GTK_RESPONSE_OK,
                             N_ELEMENTS (actions), actions);
    }

    gtk_widget_show_all (dialog);

    return dialog;
} /* responseDlgCreate() */



/* FUNCTION *******************************************************************/
/** Applies values in response plot settings dialog.
 *
 *  \param dialog       Dialog (top-level) widget.
 *  \param pDiag        Pointer to plot settings to be updated.
 *
 *  \return             0 on success, else an error number from errno.h
 ******************************************************************************/
int responseDlgApply (GtkWidget *dialog, PLOT_DIAG *pDiag)
{
    static const char *xWidgets[] =
    {
        RESPONSEDLG_OBJREF_ENTRY_STARTX,
        RESPONSEDLG_OBJREF_ENTRY_STOPX,
        RESPONSEDLG_OBJREF_CHKBTN_LOGX,
        RESPONSEDLG_OBJREF_CHKBTN_GRIDX
    };

    static const char *yWidgets[] =
    {
        RESPONSEDLG_OBJREF_ENTRY_STARTY,
        RESPONSEDLG_OBJREF_ENTRY_STOPY,
        RESPONSEDLG_OBJREF_CHKBTN_LOGY,
        RESPONSEDLG_OBJREF_CHKBTN_GRIDY
    };

    PLOT_DIAG tmpDiag = *pDiag;
    int err = getPlotAxisValues (dialog, xWidgets, 0,
                                 PLOT_AXIS_MAX, &tmpDiag.x);
    if (err == 0)
    {
        tmpDiag.y.flags &= ~PLOT_AXIS_FLAG_AUTO;

        if (gtk_toggle_button_get_active (
                GTK_TOGGLE_BUTTON (
                    HOOKUP_OBJFIND (dialog,
                                    RESPONSEDLG_OBJREF_CHKBTN_AUTOSCALE))))
        {
            tmpDiag.y.flags |= PLOT_AXIS_FLAG_AUTO;
        } /* if */

        err = getPlotAxisValues (dialog, yWidgets, PLOT_AXIS_MIN,
                                 PLOT_AXIS_MAX, &tmpDiag.y);
        if (err == 0)
        {
            if (dlgGetInt (dialog, RESPONSEDLG_OBJREF_SPIN_SAMPLES, 0,
                           RESPONSEDLG_SPIN_MAX, &tmpDiag.num))
            {
                colorItemChanged (                 /* save last changed color */
                    GTK_COMBO_BOX (
                        HOOKUP_OBJFIND (dialog,
                                        RESPONSEDLG_OBJREF_COMBO_COLOR)),
                    NULL);

                tmpDiag.style = gtk_combo_box_get_active (
                    GTK_COMBO_BOX (
                        HOOKUP_OBJFIND (dialog,
                                        RESPONSEDLG_OBJREF_COMBO_GRAPH)));

                if (gtk_toggle_button_get_active (
                        GTK_TOGGLE_BUTTON (HOOKUP_OBJFIND (dialog, RESPONSEDLG_OBJREF_APPLY_ALLX))))
                {
                    tmpDiag.x.flags |= PLOT_AXIS_FLAG_USER;
                } /* if */

                *pDiag = tmpDiag;
                memcpy (pDiag->colors, responseDlgColorVals,
                        sizeof (responseDlgColorVals));
            } /* if */
            else
            {
                err = ERANGE;
            } /* else */
        } /* if */
    } /* if */

    return err;
} /* responseDlgApply() */
