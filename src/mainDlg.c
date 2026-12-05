/**
 * \file        mainDlg.c
 * \brief       Main dialog elements (right, bottom of window) handling.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */



/* INCLUDE FILES **************************************************************/

#include "gui.h"
#include "dfcgen.h"
#include "dfcProject.h"
#include "cfgSettings.h"
#include "mainDlg.h"
#include "designDlg.h"
#include "fileDlg.h"
#include "editDlg.h"
#include "helpDlg.h"
#include "rootsPlot.h"
#include "responseWin.h"
#include "filterSupport.h"
#include "filterPrint.h"   /* filterPrintCoeffs() */
#include "dialogSupport.h"


/* LOCAL TYPE DECLARATIONS ****************************************************/



/** Function that operates on selected coefficients.
 */
typedef BOOL (* MAINDLG_COEFF_OPERATION) (FLTCOEFF *pFilter,
                                          MATHPOLY *poly, int index);



/** Coefficients modification action descriptor 
 */
typedef struct
{
    GtkWidget *btn;             /**< \c GtkButton associated with this action */
    GtkWidget *menu;          /**< \c GtkMenuItem associated with this action */
    MAINDLG_COEFF_OPERATION op;
    char *label;          /**< label text of menuitem (describing the action) */
    char *stock;                               /**< stock item identification */
    char *tooltip;
} MAINDLG_COEFF_ACTION;



/** Column identifiers for coefficients list GtkTreeview model.
 */
typedef enum
{
   MAINDLG_LIST_COLUMN_INDEX = 0,
   MAINDLG_LIST_COLUMN_COEFF = 1,

   MAINDLG_LIST_COLUMN_SIZE
} MAINDLG_LIST_COLUMN;




/* LOCAL FUNCTION DECLARATIONS ************************************************/

static void mainDlgDestroy (GtkWidget* object, gpointer user_data);
static void mainDlgQuit (GtkWidget* widget, gpointer user_data);
static BOOL mainDlgCoeffEdit (FLTCOEFF *pFilter, MATHPOLY *poly, int index);
static BOOL mainDlgCoeffsRound (FLTCOEFF *pFilter, MATHPOLY *poly, int index);
static BOOL mainDlgCoeffsFactor (FLTCOEFF *pFilter, MATHPOLY *poly, int index);
static void allowCoeffActions (BOOL active);
static int getSelectedCoeff (GtkTreeSelection *selection);
static void treeSelectionCallback (GtkTreeSelection *treeselection, gpointer user_data);

static GtkTreeView* coeffCreateListView (GtkTreeView **pOther);
static void indexCellDataFunc (GtkTreeViewColumn *column, GtkCellRenderer *renderer,
                               GtkTreeModel *model, GtkTreeIter *iter, gpointer data);
static void coeffCellDataFunc (GtkTreeViewColumn *column, GtkCellRenderer *renderer,
                               GtkTreeModel *model, GtkTreeIter *iter, gpointer data);
static void coeffFillListView (GtkTreeView *tree,  GtkListStore *store, MATHPOLY *poly);
static MATHPOLY *getSelectedPoly (FLTCOEFF* pFilter, int *pIndex);



/* LOCAL CONSTANT DEFINITIONS *************************************************/


#define MAINDLG_BTN_APPLY       "btnApply" /**< Name of \e Apply button widget */



/* LOCAL VARIABLE DEFINITIONS *************************************************/

static GtkWidget *topWidget;                            /**< Top level widget */
static GtkTreeView *treeDenominator; /**< Denominator coefficients tree widget */
static GtkTreeView *treeNumerator;    /**< Numerator coefficients tree widget */
static GtkWidget *statusbar;      /**< Statusbar in bottom line of top widget */


static MAINDLG_COEFF_ACTION mainDlgCoeffBtn[] =
{
    {
        .btn = NULL, .menu = NULL, .op = mainDlgCoeffEdit,
        .label = N_("Edit"),
        .stock = GUI_BUTTON_IMAGE_COEFF_EDIT,
        .tooltip = N_("Edit a single coefficient")
    },
    {
        .btn = NULL, .menu = NULL, .op = mainDlgCoeffsFactor,
        .label = N_("Multiply"),
        .stock = GUI_BUTTON_IMAGE_COEFF_MULTIPLY,
        .tooltip = N_("Multiply all coefficients with a factor")
    },
    {
        .btn = NULL, .menu = NULL, .op = mainDlgCoeffsRound,
        .label = N_("Round"),
        .stock = GUI_BUTTON_IMAGE_COEFF_ROUND,
        .tooltip = N_("Round all coefficients")
    }
};



/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** This function is called if the main (top-level) widget is destroyed.
 *
 *  \param object       GtkWidget of top-level window which is destroyed.
 *  \param user_data    User data as passed to function g_signal_connect (unused).
 *
 ******************************************************************************/
static void mainDlgDestroy (GtkWidget* object, gpointer user_data)
{
    gtk_main_quit ();
} /* mainDlgDestroy() */



/* FUNCTION *******************************************************************/
/** This function is called if either \e Quit is choosen from the main menu
 *  or the \e Exit button in toolbar clicked.
 *
 *  \param widget       \e GtkMenuItem or \e GtkToolItem for application quit.
 *  \param user_data    User data as passed to function g_signal_connect (unused).
 *
 ******************************************************************************/
static void mainDlgQuit (GtkWidget* widget, gpointer user_data)
{
    gint ack = GTK_RESPONSE_YES;
    ASSERT (topWidget != NULL);

    if ((dfcPrjGetFilter () != NULL) &&
        !(dfcPrjGetFlags () & DFCPRJ_FLAG_SAVED))
    {
        ack = dlgAsk (topWidget,
                      _("The current filter/system has not been saved.\n"
                        "Are you sure to quit now?"));
    } /* if */

    if (ack == GTK_RESPONSE_YES)
    {
        gtk_widget_destroy (topWidget);
    } /* if */

} /* mainDlgQuit() */



/* FUNCTION *******************************************************************/
/** This function determines the index of the associated coefficient from a
 *  numerator or denominator GtkTreeview list.
 *
 *  \param selection    The current selection from numerator or denominator list.
 *
 *  \return             Returns the index of selected coefficient (if there is
 *                      one selected) or -1 if no coefficient is selected.
 ******************************************************************************/
static int getSelectedCoeff (GtkTreeSelection *selection)
{
    int index, *pIndex;
    GtkTreeModel *model;
    GtkTreeIter iter;
    GtkTreePath* path;

    if (!gtk_tree_selection_get_selected (selection, &model, &iter))
    {
        return -1;                                        /* nothing selected */
    } /* if */

    path = gtk_tree_model_get_path (model, &iter);
    pIndex = gtk_tree_path_get_indices (path);

    if (pIndex == NULL)
    {
        return -1;
    } /* if */

    index = *pIndex;
    gtk_tree_path_free (path);

    return index;
} /* getSelectedCoeff() */



/* FUNCTION *******************************************************************/
/** Determines selected polynomial and coefficient from the numerator and
 *  denominator (GtkTreeView) list.
 *
 *  \param pFilter      Pointer to filter which is currently displayed in the
 *                      GtkTreeView coefficients list.
 *  \param pIndex       Pointer to buffer which gets the index of selected
 *                      coefficient (if there is one).
 *
 *  \return             Selected polynomial (\p pFilter->den or \p Filter->num)
 *                      or NULL if nothing is selected.
 ******************************************************************************/
static MATHPOLY *getSelectedPoly (FLTCOEFF* pFilter, int *pIndex)
{
    int idx;

    if (pIndex == NULL)
    {
        pIndex = &idx;
    } /* if */

    *pIndex = getSelectedCoeff (gtk_tree_view_get_selection (treeNumerator));

    if (*pIndex >= 0)
    {
        return &pFilter->num;
    } /* if */

    *pIndex = getSelectedCoeff (gtk_tree_view_get_selection (treeDenominator));

    if (*pIndex >= 0)
    {
        return &pFilter->den;
    } /* if */

    return NULL;
} /* getSelectedPoly() */



/* FUNCTION *******************************************************************/
/** Operation which is performed when the \e Edit button is clicked (called from
 *  function mainDlgCoeffAction(), type is MAINDLG_COEFF_OPERATION).
 *
 *  \param pFilter      Pointer to filter which is currently displayed in the
 *                      GtkTreeView coefficients list.
 *  \param poly         Pointer to selected coefficients (\p pFilter->num or
 *                      \p pFilter->den)
 *  \param index        Index of selected coefficient in vector \p poly->coeff.
 *
 *  \return             TRUE if the operation was really performed, else
 *                      FALSE (means no coefficient has changed).
 ******************************************************************************/
static BOOL mainDlgCoeffEdit (FLTCOEFF *pFilter, MATHPOLY *poly, int index)
{
    char *intro =
        g_strdup_printf (_("Changes coefficient of tap z<sup>-%d</sup> in"
                           " the selected list to a new value."), index);

    BOOL ret = dlgPopupDouble (topWidget,
                               _("Edit coefficient"),
                               _("_New"), intro, poly->coeff + index);
    g_free (intro);

    return ret;
} /* mainDlgCoeffEdit() */



/* FUNCTION *******************************************************************/
/** Operation which is performed when the \e Factor button is clicked (called
 *  from function mainDlgCoeffAction(), type is MAINDLG_COEFF_OPERATION).
 *
 *  \param pFilter      Pointer to filter which is currently displayed in the
 *                      GtkTreeView coefficients list.
 *  \param poly         Pointer to selected coefficients (\p pFilter->num or
 *                      \p pFilter->den)
 *  \param index        Index of selected coefficient in vector \p poly->coeff.
 *
 *  \return             TRUE if the operation was really performed, else
 *                      FALSE (means no coefficient has changed).
 ******************************************************************************/
static BOOL mainDlgCoeffsFactor (FLTCOEFF *pFilter, MATHPOLY *poly, int index)
{
    int i;
    double factor = 1.0;

    BOOL ret = dlgPopupDouble (topWidget,
                               _("Multiply coefficients"),
                               _("_Factor"),
                               _("Multiplies all coefficients in the"
                                 " selected list with the given factor."),
                               &factor);
    if (ret)
    {
        for (i = 0; i <= poly->degree; i++)
        {
            poly->coeff[i] *= factor;
        } /* for */
    } /* if */

    return ret;
} /* mainDlgCoeffsFactor() */



/* FUNCTION *******************************************************************/
/** Operation which is performed when the \e Round button is clicked (called
 *  from function mainDlgCoeffAction(), type is MAINDLG_COEFF_OPERATION).
 *
 *  \param pFilter      Pointer to filter which is currently displayed in the
 *                      GtkTreeView coefficients list.
 *  \param poly         Pointer to selected coefficients (\p pFilter->num or
 *                      \p pFilter->den)
 *  \param index        Index of selected coefficient in vector \p poly->coeff.
 *
 *  \return             TRUE if the operation was really performed, else
 *                      FALSE (means no coefficient has changed).
 ******************************************************************************/
static BOOL mainDlgCoeffsRound (FLTCOEFF *pFilter, MATHPOLY *poly, int index)
{
    int i = dlgAsk (topWidget, _("Do you really want to round all"
                                 " coefficients in the selected list?"));
    if (i != GTK_RESPONSE_YES)                    /* user wants it (really) */
    {
        return FALSE;
    } /* if */

    for (i = 0; i <= poly->degree; i++)
    {
        poly->coeff[i] = round (poly->coeff[i]);
    } /* for */

    return TRUE;
} /* mainDlgCoeffsRound() */



/* FUNCTION *******************************************************************/
/** This function is called if a coefficients button (\e Edit, \e Factor,
 *  \e Round) or the associated menu item was clicked
 *
 *  \param widget       Associated \c GtkButton or \c GtkTreeView widget.
 *  \param user_data    User data as passed to function g_signal_connect. Here
 *                      it is a pointer to the button descriptor in array
 *                      mainDlgCoeffBtn.
 *
 ******************************************************************************/
static void mainDlgCoeffAction (GtkWidget *widget, gpointer user_data)
{
    int index, err;
    FLTCOEFF tmp;

    MAINDLG_COEFF_ACTION *pAction = user_data;

    FLTCOEFF *pFilter = dfcPrjGetFilter ();
    MATHPOLY *poly = getSelectedPoly (&tmp, &index);

    if ((pFilter != NULL) && (poly != NULL))               /* sanity checks */
    {
        topWidget = gtk_widget_get_toplevel (widget);

        if (filterDuplicate (&tmp, pFilter) == 0)      /* make temp. filter */
        {
            if (pAction->op (&tmp, poly, index))              /* performed? */
            {
                err = filterCheck (&tmp);

                if (designDlgIsSuccess (
                        topWidget, err,
                        _("Cannot implement such a filter.\n"
                          "Maybe the result of such an operation leads to "
                          "vanishing coefficients at all.")))
                {
                    dfcPrjSetFilter (FLTCLASS_NOTDEF, &tmp, NULL);
                    mainDlgUpdate ();
                } /* if */
                else  /* FLTERR_FAILURE() */
                {
                    filterFree (&tmp);
                } /* else */
            } /* if */
        } /* if */
        else
        {
            dlgError (topWidget,
                      _("Cannot perform the desired operation."
                        " It seems that all the memory is exhausted."));
        } /* else */
    } /* if */
} /* mainDlgCoeffAction() */




/* FUNCTION *******************************************************************/
/** Activates (or deactivates) the coefficients buttons.
 *
 *  \param active       TRUE if the buttons shall be activated, FALSE to
 *                      deactivate.
 *
 ******************************************************************************/
static void allowCoeffActions (BOOL active)
{
    int i;

    for (i = 0; i < N_ELEMENTS (mainDlgCoeffBtn); i++)
    {
        gtk_widget_set_sensitive (mainDlgCoeffBtn[i].btn, active);
        gtk_widget_set_sensitive (mainDlgCoeffBtn[i].menu, active);
    } /* for */
} /* allowCoeffActions() */



/* FUNCTION *******************************************************************/
/** Callback function for \e changed signal on a GtkTreeSelection associated
 *  with a coefficients list GtkTreeView.
 *
 *  \param selection    Selection of the GtkTreeView list.
 *  \param user_data    Selection of the other GtkTreeView list (user data as
 *                      passed to function g_signal_connect).
 *
 ******************************************************************************/
static void treeSelectionCallback (GtkTreeSelection *selection, gpointer user_data)
{
    int idx;
    GtkTreeSelection *other;

    ASSERT (user_data != NULL);

    idx = getSelectedCoeff (selection);
    other = gtk_tree_view_get_selection (*(GtkTreeView**)user_data);

    ASSERT (other != NULL);

    if (idx >= 0)                      /* unselected -> selected transition ? */
    {
        gtk_tree_selection_unselect_all (other);       /* deselect other list */
    } /* if */

    allowCoeffActions ((getSelectedCoeff (other) >= 0) || (idx >= 0));

} /* treeSelectionCallback() */


/* FUNCTION *******************************************************************/
/** Callback function for \e row-activated signal on a GtkTreeSelection associated
 *  with a coefficients list GtkTreeView.
 *
 *  \param treeview     Selection of the GtkTreeView list.
 *  \param path         Selection path.
 *  \param column       A GtkTreeColumn.
 *  \param user_data    Selection of the other GtkTreeView list (user data as
 *                      passed to function g_signal_connect).
 *
 ******************************************************************************/
static void treeDblClickedCallback (GtkTreeView *treeview, GtkTreePath *path,
                                    GtkTreeViewColumn *column, gpointer userdata)
{
    (void) column;                                                /* unused */
    (void) path;

    mainDlgCoeffAction (GTK_WIDGET (treeview), userdata);
}


/* FUNCTION *******************************************************************/
/** This function sets the \e markup property of an index cell instead of just
 *  using the straight mapping between the cell and the model. This is useful
 *  for customizing the cell renderer - in that case to handle markup.
 *
 *  \param column       A GtkTreeColumn
 *  \param renderer     The GtkCellRenderer that is being rendered by \p column
 *  \param model        The GtkTreeModel being rendered
 *  \param iter         A GtkTreeIter of the current row rendered
 *  \param data         User data
 *
 ******************************************************************************/
static void indexCellDataFunc (GtkTreeViewColumn *column, GtkCellRenderer *renderer,
                               GtkTreeModel *model, GtkTreeIter *iter, gpointer data)
{
    int index;
    char buf[128];

    gtk_tree_model_get (model, iter, MAINDLG_LIST_COLUMN_INDEX, &index, -1);
    g_snprintf (buf, sizeof (buf), "z<sup>-%d</sup>", index);
    g_object_set (renderer, "markup", buf, NULL);
} /* indexCellDataFunc() */


/* FUNCTION *******************************************************************/
/** This function sets the "text" property of a coefficient cell instead of just
 *  using the straight mapping between the cell and the model. This is useful
 *  for customizing the cell renderer - in that case to customize the double
 *  output precision (which normally is 6 in \e libstdc).
 *
 *  \param column       A GtkTreeColumn
 *  \param renderer     The GtkCellRenderer that is being rendered by \p column
 *  \param model        The GtkTreeModel being rendered
 *  \param iter         A GtkTreeIter of the current row rendered
 *  \param data         User data (unused)
 ******************************************************************************/
static void coeffCellDataFunc (
    GtkTreeViewColumn *column, GtkCellRenderer *renderer, GtkTreeModel *model,
    GtkTreeIter *iter, gpointer data)
{
    double coeff;
    char buf[128];

    gtk_tree_model_get (model, iter, MAINDLG_LIST_COLUMN_COEFF, &coeff, -1);
    g_snprintf (buf, sizeof (buf), "%.*G", cfgGetGeneralPrefs ()->outPrec,
                coeff + 0.0);  /* avoids output of negative sign zero: "-0" */
    g_object_set (renderer, "text", buf, NULL);
} /* coeffCellDataFunc() */



/* FUNCTION *******************************************************************/
/** \e Realize event callback for denominator coefficients list.
 *
 *  \note If the GtkTreeView has \e fixed_height mode enabled, then all columns
 *        must have its \e sizing property set to be GTK_TREE_VIEW_COLUMN_FIXED.
 *
 *  \param pOther   Pointer to a variable which holds the GtkTreeView reference.
 *
 *  \return         GtkTreeView widget associated with the coefficients list.
 *
 ******************************************************************************/
static GtkTreeView* coeffCreateListView (GtkTreeView **pOther)
{
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    GtkTreeView* tree;

    /* 1st step: create the model (GtkListStore)
     */
    GtkListStore *store = gtk_list_store_new (MAINDLG_LIST_COLUMN_SIZE,
                                              G_TYPE_INT, G_TYPE_DOUBLE);
    /* 2nd step: create the tree view
     */
    tree = GTK_TREE_VIEW (gtk_tree_view_new ());
    gtk_tree_view_set_hover_expand (tree, TRUE);
    gtk_tree_selection_set_mode (gtk_tree_view_get_selection (tree), GTK_SELECTION_SINGLE);
    gtk_tree_view_set_search_column (tree, MAINDLG_LIST_COLUMN_INDEX);

    /* 3rd step: create all columns
     */
    renderer = gtk_cell_renderer_text_new ();
    column = gtk_tree_view_column_new_with_attributes (_("Tap"), renderer,
                                                       "markup", MAINDLG_LIST_COLUMN_INDEX,
                                                       NULL);
    gtk_tree_view_column_set_cell_data_func (column, renderer,
                                             indexCellDataFunc, NULL, NULL);
    gtk_tree_view_column_set_resizable (column, TRUE);
    gtk_tree_view_column_set_sort_column_id (column, MAINDLG_LIST_COLUMN_INDEX);
    gtk_tree_view_column_set_sizing (GTK_TREE_VIEW_COLUMN (column), GTK_TREE_VIEW_COLUMN_AUTOSIZE);
    gtk_tree_view_append_column (tree, column);

    renderer = gtk_cell_renderer_text_new ();
    column = gtk_tree_view_column_new_with_attributes (_("Coefficient"), renderer,
                                                       "text", MAINDLG_LIST_COLUMN_COEFF,
                                                       NULL);
    gtk_tree_view_column_set_cell_data_func (column, renderer,
                                             coeffCellDataFunc, NULL, NULL);
    gtk_tree_view_column_set_resizable (column, TRUE);
    gtk_tree_view_column_set_sizing (GTK_TREE_VIEW_COLUMN (column),
                                     GTK_TREE_VIEW_COLUMN_AUTOSIZE);
    gtk_tree_view_append_column (tree, column);

    /* 4th step: set model into tree view (and show widget)
     */
    gtk_tree_view_set_model (tree, GTK_TREE_MODEL (store));
    g_object_unref (G_OBJECT (store));        /* view now holds the reference */

    /* 5th step: Connect to "changed" and "row-activated" signal
     */
    g_signal_connect_after ((gpointer) gtk_tree_view_get_selection (tree), "changed",
                            G_CALLBACK (treeSelectionCallback), pOther);

    g_signal_connect(tree, "row-activated",
                     G_CALLBACK (treeDblClickedCallback), &mainDlgCoeffBtn[0]);

    return tree;
} /* coeffCreateListView() */



/* FUNCTION *******************************************************************/
/** Fills a GtkTreeView coefficients list with data (but does not clear it).
 *
 *  \param tree         The GtkTreeView widget to be filled with coefficients.
 *  \param store        The associated list store.
 *  \param poly         Pointer to polynomial coefficients to be filled in.
 *
 ******************************************************************************/
static void coeffFillListView (GtkTreeView *tree, GtkListStore *store, MATHPOLY *poly)
{
    int i;
    GtkTreeIter iter;                                       /* store iterator */

    for (i = 0; i <= poly->degree; i++)
    {
        gtk_list_store_append (store, &iter);   /* add new row & get iterator */
        gtk_list_store_set (store, &iter, MAINDLG_LIST_COLUMN_INDEX, i,
                            MAINDLG_LIST_COLUMN_COEFF, poly->coeff[i], -1);
    } /* for */
} /* coeffFillListView() */



/* FUNCTION *******************************************************************/
/** Force re-drawing the coefficients lists.
 *
 *  \param pFilter      Pointer to filter which is currently displayed in the
 *                      GtkTreeView coefficients list.
 ******************************************************************************/
static void coeffRedrawListViews (FLTCOEFF *pFilter)
{
    GtkListStore *storeNum = GTK_LIST_STORE (gtk_tree_view_get_model (treeNumerator));
    GtkListStore *storeDen = GTK_LIST_STORE (gtk_tree_view_get_model (treeDenominator));

    gtk_list_store_clear (storeNum);
    gtk_list_store_clear (storeDen);

    if (pFilter != NULL)
    {
        coeffFillListView (treeNumerator, storeNum, &pFilter->num);
        coeffFillListView (treeDenominator, storeDen, &pFilter->den);
    } /* if */

} /* coeffRedrawListViews() */



/* EXPORTED FUNCTION DEFINITIONS **********************************************/


/* FUNCTION *******************************************************************/
/** DFCGen dialog creation.
 *
 *
 *  \param rootWin      Top level widget, a \c GtkWindow.
 *  \param pPrefs       Pointer to general preferences.
 *
 ******************************************************************************/
void mainDlgCreate (GtkWidget *rootWin, const CFG_GENERAL_SETTINGS *pPrefs)
{
    int i;
    BOOL noRootsAnlys; /* don't do roots calculation (for stability analysis) */
    MAINDLG_COEFF_ACTION *pAction;
    GtkRequisition size;

    GtkWidget *menuMain, *menuMainItem, *menuContainer, *submenuContainer;
    GtkWidget *toolbarMain, *menuItem;
    GtkWidget *widget, *label, *table, *button;
    GtkWidget *hbox1, *hbox2, *vbox1, *hboxFilterBtn, *vpaneFilter;
    GtkWidget *boxDesignDlg, *boxFilterDlg, *comboFilterClass;

    GtkAccelGroup *accelGroup = gtk_accel_group_new ();

    topWidget = rootWin;                              /* save for later use */

#ifndef G_OS_WIN32
    {
        /* On Win32 the compiled-in resource should be used as icon
         */
        GdkPixbuf *iconPixbuf = createPixbufFromFile (PACKAGE_ICON);

        if (iconPixbuf != NULL)
        {
            gtk_window_set_icon (GTK_WINDOW (topWidget), iconPixbuf);
            g_object_unref (iconPixbuf);
        } /* if */
    }
#endif /* G_OS_WIN32 */

    gtk_window_set_role (GTK_WINDOW (topWidget), PACKAGE);
    g_signal_connect ((gpointer) topWidget, "destroy",
                      G_CALLBACK (mainDlgDestroy), NULL);

    vbox1 = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);
    gtk_container_set_border_width (GTK_CONTAINER (vbox1), GUI_DIALOG_BORDER_WIDTH);
    gtk_container_add (GTK_CONTAINER (topWidget), vbox1);

    menuMain = gtk_menu_bar_new ();
    gtk_box_pack_start (GTK_BOX (vbox1), menuMain, FALSE, FALSE, 0);

    menuMainItem = gtk_menu_item_new_with_mnemonic (_("_File"));
    gtk_container_add (GTK_CONTAINER (menuMain), menuMainItem);

    menuContainer = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (menuMainItem), menuContainer);

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_NEW, GUI_MENU_IMAGE_NEW, accelGroup, GDK_KEY_n);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (fileDlgNewActivate),
                      NULL);

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_OPEN, GUI_MENU_IMAGE_OPEN, accelGroup, GDK_KEY_o);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (fileDlgOpenActivate),
                      NULL);

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_SAVE, GUI_MENU_IMAGE_SAVE, accelGroup, GDK_KEY_s);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (fileDlgSaveActivate),
                      NULL);
    GLADE_HOOKUP_OBJECT (topWidget, menuItem, "menuItemFileSave");

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_SAVE_AS, GUI_MENU_IMAGE_SAVE_AS, accelGroup, GDK_KEY_VoidSymbol);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (fileDlgSaveAsActivate),
                      NULL);
    GLADE_HOOKUP_OBJECT (topWidget, menuItem, "menuItemFileSaveAs");

    menuItem = gtk_separator_menu_item_new ();             /* separator line */
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_EXPORT, GUI_MENU_IMAGE_EXPORT, accelGroup, GDK_KEY_e);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (fileDlgExportActivate),
                      NULL);
    GLADE_HOOKUP_OBJECT (topWidget, menuItem, "menuItemFileExport");

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_PRINT, GUI_MENU_IMAGE_PRINT, accelGroup, GDK_KEY_p);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (filterPrintCoeffs),
                      NULL);
    GLADE_HOOKUP_OBJECT (topWidget, menuItem, "menuItemFilePrint");

    widget = gtk_separator_menu_item_new ();
    gtk_container_add (GTK_CONTAINER (menuContainer), widget);
    gtk_widget_set_sensitive (widget, FALSE);

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_QUIT, GUI_MENU_IMAGE_QUIT, accelGroup, GDK_KEY_q);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (mainDlgQuit),
                      NULL);

    menuMainItem = gtk_menu_item_new_with_mnemonic (_("_Edit"));
    gtk_container_add (GTK_CONTAINER (menuMain), menuMainItem);

    menuContainer = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (menuMainItem), menuContainer);

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_INFO, GUI_MENU_IMAGE_INFO, accelGroup, GDK_KEY_VoidSymbol);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (editDlgInfoActivate), NULL);

    widget = gtk_menu_item_new_with_mnemonic (_("Coefficient(s)"));
    gtk_container_add (GTK_CONTAINER (menuContainer), widget);
    submenuContainer = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (widget), submenuContainer);

    for (i = 0, pAction = mainDlgCoeffBtn;
         i < N_ELEMENTS (mainDlgCoeffBtn);
         i++, pAction++)
    {
        pAction->menu = createImageMenuItem (
            gettext (pAction->label), pAction->stock, accelGroup, GDK_KEY_VoidSymbol);
        gtk_container_add (GTK_CONTAINER (submenuContainer), pAction->menu);
        gtk_widget_set_sensitive (GTK_WIDGET(pAction->menu), FALSE);
        g_signal_connect ((gpointer) pAction->menu, "activate",
                          G_CALLBACK (mainDlgCoeffAction), pAction);
    } /* for */

    widget = gtk_separator_menu_item_new ();
    gtk_container_add (GTK_CONTAINER (menuContainer), widget);
    gtk_widget_set_sensitive (widget, FALSE);

    menuItem = createImageMenuItem (GUI_MENU_LABEL_SETTINGS, GUI_MENU_IMAGE_PREFS,
                                    accelGroup, GDK_KEY_VoidSymbol);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (editDlgSettingsActivate), NULL);

    menuMainItem = gtk_menu_item_new_with_mnemonic (_("_View"));
    gtk_container_add (GTK_CONTAINER (menuMain), menuMainItem);

    menuContainer = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (menuMainItem), menuContainer);

    menuItem = gtk_check_menu_item_new_with_mnemonic (_("_Magnitude Response"));
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (responseWinMenuActivate),
                      GINT_TO_POINTER (RESPONSE_TYPE_MAGNITUDE));

    menuItem = gtk_check_menu_item_new_with_mnemonic (_("_Attenuation Curve"));
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (responseWinMenuActivate),
                      GINT_TO_POINTER (RESPONSE_TYPE_ATTENUATION));

    menuItem = gtk_check_menu_item_new_with_mnemonic (_("_Characteristic Function"));
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (responseWinMenuActivate),
                      GINT_TO_POINTER (RESPONSE_TYPE_CHAR));

    menuItem = gtk_check_menu_item_new_with_mnemonic (_("_Phase Response"));
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (responseWinMenuActivate),
                      GINT_TO_POINTER (RESPONSE_TYPE_PHASE));

    menuItem = gtk_check_menu_item_new_with_mnemonic (_("Phase _Delay"));
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (responseWinMenuActivate),
                      GINT_TO_POINTER (RESPONSE_TYPE_DELAY));

    menuItem = gtk_check_menu_item_new_with_mnemonic (_("_Group Delay"));
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (responseWinMenuActivate),
                      GINT_TO_POINTER (RESPONSE_TYPE_GROUP));

    menuItem = gtk_check_menu_item_new_with_mnemonic (_("_Impulse Response"));
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (responseWinMenuActivate),
                      GINT_TO_POINTER (RESPONSE_TYPE_IMPULSE));

    menuItem = gtk_check_menu_item_new_with_mnemonic (_("_Step Response"));
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (responseWinMenuActivate),
                      GINT_TO_POINTER (RESPONSE_TYPE_STEP));

    menuMainItem = gtk_menu_item_new_with_mnemonic (GUI_MENU_LABEL_HELP);
    gtk_container_add (GTK_CONTAINER (menuMain), menuMainItem);

    menuContainer = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (menuMainItem), menuContainer);

    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_MANUAL, GUI_MENU_IMAGE_HELP, accelGroup, GDK_KEY_h);
    gtk_widget_set_sensitive (menuItem, PACKAGE_HELP_ENABLE);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
#if PACKAGE_HELP_ENABLE
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (helpDlgMenuManualActivate),
                      NULL);
#endif /* PACKAGE_HELP_ENABLE */
    menuItem = createImageMenuItem (
        GUI_MENU_LABEL_ABOUT, GUI_MENU_IMAGE_ABOUT, accelGroup, GDK_KEY_VoidSymbol);
    gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
    g_signal_connect ((gpointer) menuItem, "activate",
                      G_CALLBACK (helpDlgMenuAboutActivate),
                      NULL);

    toolbarMain = gtk_toolbar_new ();
    gtk_box_pack_start (GTK_BOX (vbox1), toolbarMain, FALSE, FALSE, 0);
    gtk_toolbar_set_style (GTK_TOOLBAR (toolbarMain), GTK_TOOLBAR_BOTH);

    widget = (GtkWidget*) gtk_tool_item_new ();
    gtk_container_add (GTK_CONTAINER (toolbarMain), widget);

    button = (GtkWidget*) gtk_tool_button_new (
        gtk_image_new_from_icon_name (GUI_MENU_IMAGE_OPEN,
                                      GTK_ICON_SIZE_LARGE_TOOLBAR),
        GUI_MENU_LABEL_OPEN);
    gtk_tool_button_set_use_underline (GTK_TOOL_BUTTON (button), TRUE);
    gtk_container_add (GTK_CONTAINER (toolbarMain), button);
    g_signal_connect ((gpointer) button, "clicked",
                      G_CALLBACK (fileDlgOpenActivate),
                      NULL);

    button = (GtkWidget*) gtk_tool_button_new (
        gtk_image_new_from_icon_name (GUI_MENU_IMAGE_SAVE,
                                      GTK_ICON_SIZE_LARGE_TOOLBAR),
        GUI_MENU_LABEL_SAVE);
    gtk_tool_button_set_use_underline (GTK_TOOL_BUTTON (button), TRUE);
    gtk_container_add (GTK_CONTAINER (toolbarMain), button);
    g_signal_connect ((gpointer) button, "clicked",
                      G_CALLBACK (fileDlgSaveActivate),
                      NULL);
    GLADE_HOOKUP_OBJECT (topWidget, button, "toolBtnSave");

    button = (GtkWidget*) gtk_tool_button_new (
        gtk_image_new_from_icon_name (GUI_MENU_IMAGE_NEW,
                                      GTK_ICON_SIZE_LARGE_TOOLBAR),
        GUI_MENU_LABEL_NEW);
    gtk_tool_button_set_use_underline (GTK_TOOL_BUTTON (button), TRUE);
    gtk_container_add (GTK_CONTAINER (toolbarMain), button);
    g_signal_connect ((gpointer) button, "clicked",
                      G_CALLBACK (fileDlgNewActivate), NULL);

    widget = (GtkWidget*) gtk_separator_tool_item_new ();
    gtk_container_add (GTK_CONTAINER (toolbarMain), widget);

    button = (GtkWidget*) gtk_tool_button_new (
        gtk_image_new_from_icon_name (GUI_MENU_IMAGE_PREFS,
                                      GTK_ICON_SIZE_LARGE_TOOLBAR),
        GUI_MENU_LABEL_SETTINGS);
    gtk_tool_button_set_use_underline (GTK_TOOL_BUTTON (button), TRUE);
    gtk_container_add (GTK_CONTAINER (toolbarMain), button);
    g_signal_connect ((gpointer) button, "clicked",
                      G_CALLBACK (editDlgSettingsActivate), NULL);

    widget = (GtkWidget*) gtk_separator_tool_item_new ();
    gtk_container_add (GTK_CONTAINER (toolbarMain), widget);

    button = (GtkWidget*) gtk_tool_button_new (
        gtk_image_new_from_icon_name (GUI_MENU_IMAGE_QUIT,
                                      GTK_ICON_SIZE_LARGE_TOOLBAR),
        GUI_MENU_LABEL_QUIT);
    gtk_tool_button_set_use_underline (GTK_TOOL_BUTTON (button), TRUE);
    gtk_container_add (GTK_CONTAINER (toolbarMain), button);
    g_signal_connect ((gpointer) button, "clicked", G_CALLBACK (mainDlgQuit), NULL);

    hbox1 = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, GUI_DIALOG_CHILD_HSPACING);
    gtk_box_pack_start (GTK_BOX (vbox1), hbox1, TRUE, TRUE, 0);

    /* vertical design dialog box (inside hbox1) */
    boxDesignDlg = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);
    gtk_box_pack_start (GTK_BOX (hbox1), boxDesignDlg, FALSE, FALSE, 0);

    hbox2 = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, GUI_DIALOG_CHILD_HSPACING);
    gtk_box_pack_start (GTK_BOX (boxDesignDlg), hbox2, FALSE, FALSE,
                        GUI_DIALOG_CHILD_HSPACING);

    /* "Class" combobox */
    label = gtk_label_new_with_mnemonic (_("<b>_Class</b>"));
    gtk_label_set_use_markup (GTK_LABEL (label), TRUE);
    gtk_box_pack_start (GTK_BOX (hbox2), label, FALSE, FALSE, 0);

    widget = gtk_event_box_new ();
    gtk_box_pack_start (GTK_BOX (hbox2), widget, FALSE, FALSE, 0);
    gtk_widget_set_tooltip_text (widget, _("Class of filter (or system)"));

    comboFilterClass = gtk_combo_box_text_new ();
    gtk_container_add (GTK_CONTAINER (widget), comboFilterClass);
    gtk_label_set_mnemonic_widget (GTK_LABEL (label), comboFilterClass);

    /* action buttons */
    widget = gtk_button_box_new (GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top (widget, GUI_DIALOG_BORDER_WIDTH);
    gtk_widget_set_valign (widget, GTK_ALIGN_END);
    gtk_box_pack_start (GTK_BOX (boxDesignDlg), widget, TRUE, TRUE, 0);
    gtk_button_box_set_layout (GTK_BUTTON_BOX (widget), GTK_BUTTONBOX_SPREAD);

    button = createImageButton (GUI_BUTTON_LABEL_HELP, GUI_BUTTON_IMAGE_HELP);
    gtk_container_add (GTK_CONTAINER (widget), button);
    gtk_widget_set_tooltip_text (button, _("Help"));
    gtk_widget_set_sensitive (button, PACKAGE_HELP_ENABLE);
#if PACKAGE_HELP_ENABLE
    g_signal_connect ((gpointer) button, "clicked",
                      G_CALLBACK (designDlgHelp), comboFilterClass);
#endif /* PACKAGE_HELP_ENABLE */
    button = createImageButton (GUI_BUTTON_LABEL_APPLY, GUI_BUTTON_IMAGE_APPLY);
    gtk_container_add (GTK_CONTAINER (widget), button);
    gtk_widget_set_can_default (button, TRUE);
    g_signal_connect ((gpointer) button, "clicked",
                      G_CALLBACK (designDlgApply), comboFilterClass);
    gtk_widget_set_tooltip_text (button, _("Apply input data"));
    GLADE_HOOKUP_OBJECT (topWidget, button, MAINDLG_BTN_APPLY);

    /* create right side (vertical) GtkBox used to display filter data */
    boxFilterDlg = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);
    gtk_box_pack_start (GTK_BOX (hbox1), boxFilterDlg, TRUE, TRUE, 0);

    table = gtk_grid_new ();  /* coefficients: gtk_table_new (2, 2, FALSE); */
    gtk_grid_set_row_spacing (GTK_GRID (table), GUI_DIALOG_CHILD_VSPACING);
    gtk_grid_set_column_spacing (GTK_GRID (table), GUI_DIALOG_CHILD_HSPACING);
    gtk_container_set_border_width (GTK_CONTAINER (table), GUI_DIALOG_BORDER_WIDTH);
    gtk_grid_set_column_homogeneous (GTK_GRID (table), TRUE);

    noRootsAnlys = pPrefs->flags & CFG_PREFS_FLAG_ANLYS_NOROOTS;

    if (noRootsAnlys)  /* NO roots calculation? */
    {
        gtk_box_pack_start (GTK_BOX (boxFilterDlg), table, TRUE, TRUE, 0);
    } /* if */
    else                   /* with roots display (and stability analsysis)? */
    {             /* create GtkPaned used to display roots and coefficients */
        GtkWidget *draw = rootsPlotCreate ();

        vpaneFilter = gtk_paned_new (GTK_ORIENTATION_VERTICAL);
#if GTK_CHECK_VERSION(3, 16, 0)
        gtk_paned_set_wide_handle (GTK_PANED (vpaneFilter), TRUE);
#endif
        gtk_box_pack_start (GTK_BOX (boxFilterDlg), vpaneFilter, TRUE, TRUE, 0);

        widget = gtk_frame_new (NULL);
        gtk_container_set_border_width (GTK_CONTAINER (widget), GUI_DIALOG_BORDER_WIDTH);
        gtk_paned_pack1 (GTK_PANED (vpaneFilter), widget, FALSE, FALSE);
        gtk_container_add (GTK_CONTAINER (widget), draw);
        GLADE_HOOKUP_OBJECT (topWidget, draw, DESIGN_DLG_OBJREF_DRAW_ROOTS);

        label = gtk_label_new (_("<b>Roots</b>"));
        gtk_frame_set_label_widget (GTK_FRAME (widget), label);
        gtk_label_set_use_markup (GTK_LABEL (label), TRUE);

        gtk_paned_pack2 (GTK_PANED (vpaneFilter), table, TRUE, TRUE);
    } /* else */

    widget = gtk_scrolled_window_new (NULL, NULL);
    gtk_grid_attach (GTK_GRID (table), widget, 1, 1, 1, 1);
    gtk_widget_set_halign (widget, GTK_ALIGN_FILL);
    gtk_widget_set_hexpand (widget, TRUE);
    gtk_widget_set_valign (widget, GTK_ALIGN_FILL);
    gtk_widget_set_vexpand (widget, TRUE);
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (widget), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (widget), GTK_SHADOW_IN);

    treeDenominator = coeffCreateListView (&treeNumerator);
    gtk_container_add (GTK_CONTAINER (widget), GTK_WIDGET (treeDenominator));
    gtk_widget_set_tooltip_text (GTK_WIDGET (treeDenominator), _("Denominator coefficients"));

    widget = gtk_scrolled_window_new (NULL, NULL);
    gtk_grid_attach (GTK_GRID (table), widget, 0, 1, 1, 1);
    gtk_widget_set_halign (widget, GTK_ALIGN_FILL);
    gtk_widget_set_hexpand (widget, TRUE);
    gtk_widget_set_valign (widget, GTK_ALIGN_FILL);
    gtk_widget_set_vexpand (widget, TRUE);
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (widget), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (widget), GTK_SHADOW_IN);

    treeNumerator = coeffCreateListView (&treeDenominator);
    gtk_container_add (GTK_CONTAINER (widget), GTK_WIDGET (treeNumerator));
    gtk_widget_set_tooltip_text (GTK_WIDGET (treeNumerator), _("Numerator coefficients"));

    label = gtk_label_new (_("<b>Numerator</b>"));
    gtk_grid_attach (GTK_GRID (table), label, 0, 0, 1, 1);
    gtk_widget_set_halign (label, GTK_ALIGN_FILL);
    gtk_label_set_use_markup (GTK_LABEL (label), TRUE);
    gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);

    label = gtk_label_new (_("<b>Denominator</b>"));
    gtk_grid_attach (GTK_GRID (table), label, 1, 0, 1, 1);
    gtk_widget_set_halign (widget, GTK_ALIGN_FILL);
    gtk_label_set_use_markup (GTK_LABEL (label), TRUE);
    gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);

    /* coefficients buttons (with some extra space above) */
    hboxFilterBtn = gtk_button_box_new (GTK_ORIENTATION_HORIZONTAL);
    gtk_box_set_spacing (GTK_BOX (hboxFilterBtn), GUI_DIALOG_CHILD_HSPACING);
    gtk_box_pack_start (GTK_BOX (boxFilterDlg), hboxFilterBtn, FALSE, FALSE, 0);
    gtk_widget_set_margin_top (hboxFilterBtn, GUI_DIALOG_BORDER_WIDTH);
    /* align buttons left/right border with roots/table boundaries */
    gtk_widget_set_margin_start (hboxFilterBtn, GUI_DIALOG_BORDER_WIDTH);
    gtk_widget_set_margin_end (hboxFilterBtn, GUI_DIALOG_BORDER_WIDTH);

    for (i = 0, pAction = mainDlgCoeffBtn;
         i < N_ELEMENTS (mainDlgCoeffBtn);
         i++, pAction++)
    {
        pAction->btn = createImageButton (gettext (pAction->label),
                                          pAction->stock);
        gtk_container_add (GTK_CONTAINER (hboxFilterBtn), pAction->btn);
        gtk_widget_set_sensitive (pAction->btn, FALSE);
        gtk_widget_set_tooltip_text (pAction->btn, gettext (pAction->tooltip));

        g_signal_connect ((gpointer) pAction->btn, "clicked",
                          G_CALLBACK (mainDlgCoeffAction), pAction);
    } /* for */

    /* statusbar with separator on top */
    widget = gtk_separator_new (GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top (widget, GUI_DIALOG_BORDER_WIDTH);
    gtk_box_pack_start (GTK_BOX (vbox1), widget, FALSE, FALSE, 0);

    statusbar = gtk_statusbar_new ();
    gtk_box_pack_start (GTK_BOX (vbox1), statusbar, FALSE, FALSE, 0);

    g_signal_connect ((gpointer) boxDesignDlg, "realize",
                      G_CALLBACK (designDlgBoxRealize),
                      NULL);
    g_signal_connect ((gpointer) comboFilterClass, "changed",
                      G_CALLBACK (designDlgOnFilterComboChanged),
                      NULL);

    /* store pointers to some widgets, for use with lookup_widget() */
    GLADE_HOOKUP_OBJECT (topWidget, boxDesignDlg, DESIGN_DLG_OBJREF_VBOX_DESIGN);
    GLADE_HOOKUP_OBJECT (topWidget, comboFilterClass, DESIGN_DLG_OBJREF_COMBO_CLASS);

    gtk_window_add_accel_group (GTK_WINDOW (topWidget), accelGroup);
    gtk_widget_show_all (topWidget);
    gtk_widget_grab_focus (comboFilterClass);

    mainDlgRedraw (NULL);                              /* set initial state */

    if (!noRootsAnlys)
    {
        gtk_widget_get_preferred_size (boxDesignDlg, NULL, &size);
        gtk_paned_set_position (GTK_PANED (vpaneFilter), size.height / 2);
    } /* if */

} /* mainDlgCreate() */



/* FUNCTION *******************************************************************/
/** Updates the statusbar (project info, system stability, etc).
 *
 ******************************************************************************/
void mainDlgUpdateStatusbar ()
{
    static guint prjInfoMsgId, prjInfoContextId;
    static BOOL firstCall = TRUE;

    FLTCOEFF* pFilter;
    char *msg, *status = NULL;

    const DFCPRJ_INFO *pInfo = dfcPrjGetInfo ();

    if (firstCall)
    {
        prjInfoContextId =
            gtk_statusbar_get_context_id (GTK_STATUSBAR (statusbar),
                                          PACKAGE "Project Info");
        firstCall = FALSE;
    } /* if */
    else
    {
        gtk_statusbar_remove (GTK_STATUSBAR (statusbar), prjInfoContextId,
                              prjInfoMsgId);
    } /* else */


    pFilter = dfcPrjGetFilter ();

    if ((pFilter != NULL) && /* roots calculation (stability anlys) enabled? */
        (lookup_widget (topWidget, DESIGN_DLG_OBJREF_DRAW_ROOTS) != NULL))
    {
        switch (isFilterStable (pFilter))
        {
            case FLTERR_NONE:
                status = N_("system stability good");
                break;

            case FLTERR_WARN_UNSTABLE:
                status = N_("system NOT stable");
                break;

            default:
                break;
        } /* switch */
    } /* if */

    if (status == NULL)
    {
        if (pInfo->title == NULL)                   /* no title, no status? */
        {
            msg = g_strdup ("");
        }
        else
        {
            msg = g_strdup (pInfo->title);
        }
    } /* if */
    else                                      /* we have a stability status */
    {
        if (pInfo->title == NULL)                  /* no title, but status? */
        {
            msg = g_strdup_printf ("[ %s ]", gettext (status));
        }
        else                                  /* title and status available */
        {
            msg = g_strdup_printf ("[ %s ]   %s", gettext (status), pInfo->title);
        }
    } /* else */

    prjInfoMsgId = gtk_statusbar_push (GTK_STATUSBAR (statusbar),
                                       prjInfoContextId, msg);
    g_free (msg);
} /* mainDlgUpdateStatusbar() */



/* FUNCTION *******************************************************************/
/** Redraw coefficients, roots, statusbar and response windows in main widget,
 *  but do not change the design dialog.
 ******************************************************************************/
void mainDlgUpdate ()
{
    FLTCOEFF* pFilter = dfcPrjGetFilter ();
    BOOL valid = (pFilter != NULL);

    gtk_widget_set_sensitive (lookup_widget (topWidget, "toolBtnSave"), valid);
    gtk_widget_set_sensitive (lookup_widget (topWidget, "menuItemFileSave"), valid);
    gtk_widget_set_sensitive (lookup_widget (topWidget, "menuItemFileSaveAs"), valid);
    gtk_widget_set_sensitive (lookup_widget (topWidget, "menuItemFileExport"), valid);
    gtk_widget_set_sensitive (lookup_widget (topWidget, "menuItemFilePrint"), valid);

    coeffRedrawListViews (pFilter);
    rootsPlotUpdate (pFilter);
    mainDlgUpdateStatusbar ();
    responseWinRedraw (RESPONSE_TYPE_SIZE);

} /* mainDlgUpdate() */



/* FUNCTION *****************************************************************/
/** Redraw of really all (design dialog, coefficients, roots, statusbar and
 *  response windows), plus assigning a window title from project filename.
 *
 *  \param filename     Associated filename in filesystem coding, or NULL to
 *                      reset.
 *
 ****************************************************************************/
void mainDlgRedraw (const char* filename)
{
    designDlgRedraw (topWidget); /* update design view from current project */
    mainDlgUpdate ();              /* force update of other dialog elements */

    gtk_widget_grab_default (lookup_widget (topWidget, MAINDLG_BTN_APPLY));

    if (filename != NULL)
    {
        gchar *tmp, *utf8name = g_filename_to_utf8 (filename, -1, NULL, NULL, NULL);

        if (utf8name == NULL)             /* may be an UTF-8 conversion error */
        {
            utf8name = g_strdup (_("<i>Unknown</i>"));
        } /* if */

        tmp = g_strdup_printf ("%s: %s", PACKAGE, utf8name);
        gtk_window_set_title (GTK_WINDOW (topWidget), tmp);
        g_free (utf8name);
        g_free (tmp);

        return;
    } /* if */

    gtk_window_set_title (GTK_WINDOW (topWidget), PACKAGE);
} /* mainDlgRedraw() */
