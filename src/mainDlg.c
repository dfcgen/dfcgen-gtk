/**
 * \file        mainDlg.c
 * \brief       Main dialog elements handling.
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
#include "msgBox.h"


/* LOCAL TYPE DECLARATIONS ****************************************************/



/** Function that operates on selected coefficients.
 */
typedef BOOL (* MAINDLG_COEFF_OP) (FLTCOEFF *pFilter, MATHPOLY *poly, int index);



/** Coefficients modification action descriptor
 */
typedef struct
{
    GtkWidget *btn;             /**< \c GtkButton associated with this action */
    GtkWidget *menu;          /**< \c GtkMenuItem associated with this action */
    MAINDLG_COEFF_OP op;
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


/**
 * \brief   If \p callback is unequal to \c NULL describes a \c GtkToolItem,
 *          else a \c GtkSeparatorToolItem.
 */
typedef struct
{
    const char* domain;                   /**< \e gettext domain of \p name */
    const char* name;    /**< button label string (un-translated, \c MSGID) */
    const char* image;                         /** button image (file) name */
    const char* objref;                    /**< object reference (optional) */

    GCallback callback;         /**< callback for event &quot;clicked&quot; */
} MAINDLG_TOOLBTN_DESC;


/**
 * \brief   If \p callback is unequal to \c NULL describes a \c GtkMenuItem,
 *          else a \c GtkSeparatorMenuItem.
 */
typedef struct
{
    const char* domain;                   /**< \e gettext domain of \p name */
    const char* name;        /**< menu item label (un-translated, \c MSGID) */
    const char* image;                      /** menu item image (file) name */
    const char* objref;                    /**< object reference (optional) */
    guint accel;                                             /**< accel key */
    GCallback callback;         /**< callback for event &quot;clicked&quot; */
} MAINDLG_MENUITEM_DESC;



/* LOCAL CONSTANT DECLARATIONS ************************************************/

#define MAINDLG_OBJREF_MENU_FILE_SAVE   DLG_MAKE_OBJREF("menuItemFileSave")
#define MAINDLG_OBJREF_MENU_FILE_SAVEAS DLG_MAKE_OBJREF("menuItemFileSaveAs")
#define MAINDLG_OBJREF_MENU_FILE_EXPORT DLG_MAKE_OBJREF("menuItemFileExport")
#define MAINDLG_OBJREF_MENU_FILE_PRINT  DLG_MAKE_OBJREF("menuItemFilePrint")
#define MAINDLG_OBJREF_MENU_HELP_MANUAL DLG_MAKE_OBJREF("menuItemHelpManual")
#define MAINDLG_OBJREF_TOOLBTN_SAVE     DLG_MAKE_OBJREF("toolBtnSave")



/* LOCAL FUNCTION DECLARATIONS ************************************************/

static GtkWidget* addToolButton (GtkWidget* toolbar,
                                 const MAINDLG_TOOLBTN_DESC* desc);
static GtkWidget* addSubMenu (GtkContainer* menu, const char* name,
                              GtkAccelGroup* accelGroup,
                              int num, const MAINDLG_MENUITEM_DESC* desc);
static void mainDlgDestroy (GtkWidget* object, gpointer user_data);
static void mainDlgQuit (GtkWidget* widget, gpointer user_data);
static BOOL mainDlgCoeffEdit (FLTCOEFF *pFilter, MATHPOLY *poly, int index);
static BOOL mainDlgCoeffsRound (FLTCOEFF *pFilter, MATHPOLY *poly, int index);
static BOOL mainDlgCoeffsFactor (FLTCOEFF *pFilter, MATHPOLY *poly, int index);
static void allowCoeffActions (BOOL active);
static int getSelectedCoeff (GtkTreeSelection *selection);
static void treeSelectionCallback (GtkTreeSelection *treeselection,
                                   gpointer user_data);
static GtkTreeView* coeffCreateListView (GtkTreeView **pOther);
static void indexCellDataFunc (GtkTreeViewColumn *column, GtkCellRenderer *renderer,
                               GtkTreeModel *model, GtkTreeIter *iter, gpointer data);
static void coeffCellDataFunc (GtkTreeViewColumn *column, GtkCellRenderer *renderer,
                               GtkTreeModel *model, GtkTreeIter *iter, gpointer data);
static void coeffFillListView (GtkTreeView *tree,  GtkListStore *store, MATHPOLY *poly);
static MATHPOLY *getSelectedPoly (FLTCOEFF* pFilter, int *pIndex);



/* LOCAL CONSTANT DEFINITIONS *************************************************/


#define MAINDLG_OBJREF_BTN_APPLY        DLG_MAKE_OBJREF("btnApply") /**< Name of \e Apply button widget */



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
        .tooltip = N_("Multiply all coefficients (in selected list) with a factor")
    },
    {
        .btn = NULL, .menu = NULL, .op = mainDlgCoeffsRound,
        .label = N_("Round"),
        .stock = GUI_BUTTON_IMAGE_COEFF_ROUND,
        .tooltip = N_("Round all coefficients (in selected list)")
    }
};



/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** Add a \c GtkToolButton to a toolbar, from a descriptor.
 *
 *  \param[in] toolbar  The \c GtkToolbar the tool button must be added to.
 *  \param[in] desc     Descriptor for the tool button to be created.
 *
 *  \return             Newly created \c GtkToolButton.
 ******************************************************************************/
static GtkWidget* addToolButton (GtkWidget* toolbar,
                                 const MAINDLG_TOOLBTN_DESC* desc)
{
    GtkWidget* button;

    if (desc->callback == NULL)
    {
        button = GTK_WIDGET (gtk_separator_tool_item_new ());
    } /* if */
    else
    {
        button = GTK_WIDGET (gtk_tool_button_new (
            gtk_image_new_from_icon_name (desc->image,
                                          GTK_ICON_SIZE_LARGE_TOOLBAR),
            dgettext (desc->domain, desc->name)));

        gtk_tool_button_set_use_underline (GTK_TOOL_BUTTON (button), TRUE);

        if (desc->objref != NULL)
        {
            ASSERT (topWidget != NULL);
            HOOKUP_OBJREF (topWidget, button, desc->objref);
        } /* if */

        g_signal_connect (button, "clicked", G_CALLBACK (desc->callback), NULL);
    } /* else */

    gtk_container_add (GTK_CONTAINER (toolbar), button);

    return button;
} /* addToolButton() */



/* FUNCTION *******************************************************************/
/** Add a sub-menu to a menu container and fill with several \c GtkMenuItem,
 *  from a descriptor.
 *
 *  \param[in] menu     Parent menu container the new sub-menu must be added to.
 *  \param[in] name     Label name of new sub-menu (translated, \c MSGSTR)
 *  \param[in,out] accelGroup Accelerator group.

 *  \param num          Number of menu items in array \p desc.
 *  \param[in] desc     Descriptor for the menu items inside the sub-menu.
 *
 *  \return             Newly created \c GtkToolButton.
 ******************************************************************************/
static GtkWidget* addSubMenu (GtkContainer* menu, const char* name,
                              GtkAccelGroup* accelGroup,
                              int num, const MAINDLG_MENUITEM_DESC* desc)
{
    int i;

    GtkWidget* subItem = gtk_menu_item_new_with_mnemonic (name);
    GtkWidget* subContainer = gtk_menu_new ();

    gtk_container_add (menu, subItem);
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (subItem), subContainer);

    for (i = 0; i < num; ++i, ++desc)
    {
        if (desc->callback == NULL)
        {
            subItem = gtk_separator_menu_item_new ();     /* separator line */
        } /* if */
        else
        {
            subItem = dlgNewImageMenuItem (dgettext (desc->domain, desc->name),
                                           desc->image, accelGroup, desc->accel);
            g_signal_connect ((gpointer) subItem, "activate",
                              G_CALLBACK (desc->callback), NULL);

            if (desc->objref != NULL)
            {
                ASSERT (topWidget != NULL);
                HOOKUP_OBJREF (topWidget, subItem, desc->objref);
            } /* if */
        } /* else */

        gtk_container_add (GTK_CONTAINER (subContainer), subItem);
    } /* for */

    return subContainer;
} /* addSubMenu() */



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
 *  \param widget       \c GtkMenuItem or \e GtkToolItem for application quit.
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
        ack = msgBoxAsk (topWidget,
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
 *  function mainDlgCoeffAction(), type is MAINDLG_COEFF_OP).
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

    BOOL ret = msgBoxEditFloat (topWidget,
                                _("Edit Coefficient"),
                                _("_New"), intro, poly->coeff + index);
    g_free (intro);

    return ret;
} /* mainDlgCoeffEdit() */



/* FUNCTION *******************************************************************/
/** Operation which is performed when the \e Factor button is clicked (called
 *  from function mainDlgCoeffAction(), type is MAINDLG_COEFF_OP).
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

    BOOL ret = msgBoxEditFloat (topWidget,
                                _("Multiply Coefficients"),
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
 *  from function mainDlgCoeffAction(), type is MAINDLG_COEFF_OP).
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
    int i = msgBoxAsk (topWidget, _("Do you really want to round all"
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
        ASSERT (topWidget != NULL);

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
            msgBoxError (topWidget,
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
    GtkPaned *vpane;

    GtkWidget *boxDesignDlg, *boxFilterDlg, *comboFilterClass;
    GtkWidget *menuMain, *menuMainItem, *menuContainer, *submenuContainer;
    GtkWidget *toolbarMain, *menuItem;
    GtkWidget *widget, *label, *table, *button, *hbox, *vbox;

    GtkAccelGroup *accelGroup = gtk_accel_group_new ();

    topWidget = rootWin;                              /* save for later use */
    ASSERT (topWidget != NULL);

#ifndef G_OS_WIN32
    {
        /* On Win32 the compiled-in resource should be used as icon
         */
        GdkPixbuf *iconPixbuf = dlgNewPixbufFromFile (PACKAGE_ICON);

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

    vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);
    gtk_container_set_border_width (GTK_CONTAINER (vbox), GUI_DIALOG_BORDER_WIDTH);
    gtk_container_add (GTK_CONTAINER (topWidget), vbox);

    /* main menu bar */
    menuMain = gtk_menu_bar_new ();
    gtk_box_pack_start (GTK_BOX (vbox), menuMain, FALSE, FALSE, 0);

    { /* sub-menu "File" */
        static const MAINDLG_MENUITEM_DESC fileMenuDesc[] =
        {
            {
                .domain = GUI_MENU_LABEL_NEW_DOMAIN,
                .name = GUI_MENU_LABEL_NEW_MSGID,
                .image = GUI_MENU_IMAGE_NEW,
                .objref = NULL,
                .accel = GDK_KEY_n,
                .callback = G_CALLBACK (fileDlgNewActivate)
            },
            {
                .domain = GUI_MENU_LABEL_OPEN_DOMAIN,
                .name = GUI_MENU_LABEL_OPEN_MSGID,
                .image = GUI_MENU_IMAGE_OPEN,
                .objref = NULL,
                .accel = GDK_KEY_o,
                .callback = G_CALLBACK (fileDlgOpenActivate)
            },
            {
                .domain = GUI_MENU_LABEL_SAVE_DOMAIN,
                .name = GUI_MENU_LABEL_SAVE_MSGID,
                .image = GUI_MENU_IMAGE_SAVE,
                .objref = MAINDLG_OBJREF_MENU_FILE_SAVE,
                .accel = GDK_KEY_s,
                .callback = G_CALLBACK (fileDlgSaveActivate)
            },
            {
                .domain = GUI_MENU_LABEL_SAVEAS_DOMAIN,
                .name = GUI_MENU_LABEL_SAVEAS_MSGID,
                .image = GUI_MENU_IMAGE_SAVEAS,
                .objref = MAINDLG_OBJREF_MENU_FILE_SAVEAS,
                .accel = GDK_KEY_VoidSymbol,
                .callback = G_CALLBACK (fileDlgSaveAsActivate)
            },
            {
                .callback = NULL                          /* separator line */
            },
            {
                .domain = GUI_MENU_LABEL_EXPORT_DOMAIN,
                .name = GUI_MENU_LABEL_EXPORT_MSGID,
                .image = GUI_MENU_IMAGE_EXPORT,
                .objref = MAINDLG_OBJREF_MENU_FILE_EXPORT,
                .accel = GDK_KEY_e,
                .callback = G_CALLBACK (fileDlgExportActivate)
            },
            {
                .domain = GUI_MENU_LABEL_PRINT_DOMAIN,
                .name = GUI_MENU_LABEL_PRINT_MSGID,
                .image = GUI_MENU_IMAGE_PRINT,
                .objref = MAINDLG_OBJREF_MENU_FILE_PRINT,
                .accel = GDK_KEY_p,
                .callback = G_CALLBACK (filterPrintCoeffs)
            },
            {
                .callback = NULL                          /* separator line */
            },
            {
                .domain = GUI_MENU_LABEL_QUIT_DOMAIN,
                .name = GUI_MENU_LABEL_QUIT_MSGID,
                .image = GUI_MENU_IMAGE_QUIT,
                .objref = NULL,
                .accel = GDK_KEY_q,
                .callback = G_CALLBACK (mainDlgQuit)
            }
        };

        (void) addSubMenu (GTK_CONTAINER (menuMain), _("_File"), accelGroup,
                           N_ELEMENTS (fileMenuDesc), fileMenuDesc);
    }

    { /* sub-menu "Edit" */
        static const MAINDLG_MENUITEM_DESC editMenuDesc[] =
        {
            {
                .domain = GUI_MENU_LABEL_PREFS_DOMAIN,
                .name = GUI_MENU_LABEL_PREFS_MSGID,
                .image = GUI_MENU_IMAGE_PREFS,
                .objref = NULL,
                .accel = GDK_KEY_VoidSymbol,
                .callback = G_CALLBACK (editDlgSettingsActivate)
            },
            {
                .domain = GUI_MENU_LABEL_INFO_DOMAIN,
                .name = GUI_MENU_LABEL_INFO_MSGID,
                .image = GUI_MENU_IMAGE_INFO,
                .objref = NULL,
                .accel = GDK_KEY_VoidSymbol,
                .callback = G_CALLBACK (editDlgInfoActivate)
            }
        };

        menuContainer = addSubMenu (GTK_CONTAINER (menuMain), _("_Edit"), accelGroup,
                                    N_ELEMENTS (editMenuDesc), editMenuDesc);
    }

    widget = gtk_menu_item_new_with_label (_("Coefficient(s)"));
    gtk_container_add (GTK_CONTAINER (menuContainer), widget);
    submenuContainer = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (widget), submenuContainer);

    for (i = 0, pAction = mainDlgCoeffBtn; i < N_ELEMENTS (mainDlgCoeffBtn);
         i++, pAction++)
    {
        pAction->menu = dlgNewImageMenuItem (
            gettext (pAction->label), pAction->stock, accelGroup, GDK_KEY_VoidSymbol);
        gtk_container_add (GTK_CONTAINER (submenuContainer), pAction->menu);
        gtk_widget_set_sensitive (GTK_WIDGET (pAction->menu), FALSE);
        g_signal_connect ((gpointer) pAction->menu, "activate",
                          G_CALLBACK (mainDlgCoeffAction), pAction);
    } /* for */

    /* sub-menu "View" */
    menuMainItem = gtk_menu_item_new_with_mnemonic (_("_View"));
    gtk_container_add (GTK_CONTAINER (menuMain), menuMainItem);

    menuContainer = gtk_menu_new ();
    gtk_menu_item_set_submenu (GTK_MENU_ITEM (menuMainItem), menuContainer);

    {  /* view (check) menu items */
        const char* chkMenuItemLabels[] =
        {
            [RESPONSE_TYPE_MAGNITUDE] = N_("_Magnitude Response"),
            [RESPONSE_TYPE_ATTENUATION] = N_("_Attenuation Curve"),
            [RESPONSE_TYPE_CHAR] = N_("_Characteristic Function"),
            [RESPONSE_TYPE_PHASE] = N_("_Phase Response"),
            [RESPONSE_TYPE_DELAY] = N_("Phase _Delay"),
            [RESPONSE_TYPE_GROUP] = N_("_Group Delay"),
            [RESPONSE_TYPE_IMPULSE] = N_("_Impulse Response"),
            [RESPONSE_TYPE_STEP] = N_("_Step Response"),
        };

        for (i = 0; i < N_ELEMENTS (chkMenuItemLabels); ++i)
        {
            menuItem = gtk_check_menu_item_new_with_mnemonic (
                gettext (chkMenuItemLabels[i]));
            gtk_container_add (GTK_CONTAINER (menuContainer), menuItem);
            g_signal_connect ((gpointer) menuItem, "activate",
                              G_CALLBACK (responseWinMenuActivate),
                              GINT_TO_POINTER (i));
        } /* for */
    }

    { /* sub-menu "Help" */

        static const MAINDLG_MENUITEM_DESC helpMenuDesc[] =
        {
            {
                .domain = GUI_MENU_LABEL_MANUAL_DOMAIN,
                .name = GUI_MENU_LABEL_MANUAL_MSGID,
                .image = GUI_MENU_IMAGE_HELP,
                .objref = MAINDLG_OBJREF_MENU_HELP_MANUAL,
                .accel = GDK_KEY_h,
                .callback = G_CALLBACK (helpDlgMenuManualActivate)
            },
            {
                .domain = GUI_MENU_LABEL_ABOUT_DOMAIN,
                .name = GUI_MENU_LABEL_ABOUT_MSGID,
                .image = GUI_MENU_IMAGE_ABOUT,
                .objref = NULL,
                .accel = GDK_KEY_VoidSymbol,
                .callback = G_CALLBACK (helpDlgMenuAboutActivate)
            }
        };

        menuContainer = addSubMenu (
            GTK_CONTAINER (menuMain), GUI_MENU_LABEL_HELP_MSGSTR, accelGroup,
            N_ELEMENTS (helpMenuDesc), helpMenuDesc);
    }

    gtk_widget_set_sensitive (
        HOOKUP_OBJFIND (topWidget, MAINDLG_OBJREF_MENU_HELP_MANUAL),
        PACKAGE_HELP_ENABLE);

    /* button toolbar */
    toolbarMain = gtk_toolbar_new ();
    gtk_box_pack_start (GTK_BOX (vbox), toolbarMain, FALSE, FALSE, 0);
    gtk_toolbar_set_style (GTK_TOOLBAR (toolbarMain), GTK_TOOLBAR_BOTH);

    {
        static const MAINDLG_TOOLBTN_DESC toolBtnDesc[] =
        {
            {
                .domain = GUI_MENU_LABEL_OPEN_DOMAIN,
                .name = GUI_MENU_LABEL_OPEN_MSGID,
                .image = GUI_MENU_IMAGE_OPEN,
                .objref = NULL,
                .callback = G_CALLBACK (fileDlgOpenActivate)
            },
            {
                .domain = GUI_MENU_LABEL_SAVE_DOMAIN,
                .name = GUI_MENU_LABEL_SAVE_MSGID,
                .image = GUI_MENU_IMAGE_SAVE,
                .objref = MAINDLG_OBJREF_TOOLBTN_SAVE,
                .callback = G_CALLBACK (fileDlgSaveActivate)
            },
            {
                .domain = GUI_MENU_LABEL_NEW_DOMAIN,
                .name = GUI_MENU_LABEL_NEW_MSGID,
                .image = GUI_MENU_IMAGE_NEW,
                .objref = NULL,
                .callback = G_CALLBACK (fileDlgNewActivate)
            },
            {   /* separator */
                .callback = NULL
            },
            {
                .domain = GUI_MENU_LABEL_INFO_DOMAIN,
                .name = GUI_MENU_LABEL_INFO_MSGID,
                .image = GUI_MENU_IMAGE_INFO,
                .objref = NULL,
                .callback = G_CALLBACK (editDlgInfoActivate)
            },
            {
                .domain = GUI_MENU_LABEL_PREFS_DOMAIN,
                .name = GUI_MENU_LABEL_PREFS_MSGID,
                .image = GUI_MENU_IMAGE_PREFS,
                .objref = NULL,
                .callback = G_CALLBACK (editDlgSettingsActivate)
            },
            {   /* separator */
                .callback = NULL
            },
            {
                .domain = GUI_MENU_LABEL_QUIT_DOMAIN,
                .name = GUI_MENU_LABEL_QUIT_MSGID,
                .image = GUI_MENU_IMAGE_QUIT,
                .objref = NULL,
                .callback = G_CALLBACK (mainDlgQuit)
            }
        };

        for (i = 0; i < N_ELEMENTS (toolBtnDesc); ++i)
        {
            button = addToolButton (toolbarMain, &toolBtnDesc[i]);

            if (toolBtnDesc[i].objref != NULL)
            {                                 /* works, but ugly dependency */
                gtk_widget_set_sensitive (button, FALSE);
            } /* if */
        } /* for */
    }

    widget = (GtkWidget*) gtk_tool_item_new ();
    gtk_container_add (GTK_CONTAINER (toolbarMain), widget);

    /* horizontal box (left: design dialog, right: filter coefficients/roots) */
    hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, GUI_DIALOG_CHILD_HSPACING);
    gtk_box_pack_start (GTK_BOX (vbox), hbox, TRUE, TRUE, 0);

    /* vertical design dialog box (inside hbox) */
    boxDesignDlg = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);
    gtk_box_pack_start (GTK_BOX (hbox), boxDesignDlg, FALSE, FALSE, 0);
    HOOKUP_OBJREF (topWidget, boxDesignDlg, DESIGN_DLG_OBJREF_VBOX_DESIGN);

    /* "Class" table (two horizontal cells in boxDesignDlg) */
    table = dlgNewTable (0);
    gtk_box_pack_start (GTK_BOX (boxDesignDlg), table, FALSE, FALSE, GUI_DIALOG_BORDER_WIDTH);

    { /* "Class" combobox */
        static const DLG_COMBO_ATTACH comboClassDesc =
        {
            .left = 0, .top = 0, .width = 3,
            .front = N_("<b>_Class</b>"),
            .tooltip = N_("Class of filter/system"),
            .objref = DESIGN_DLG_OBJREF_COMBO_CLASS,
            .num = FLTCLASS_SIZE,
            .items = {
                [FLTCLASS_MISC] = N_("Miscellaneous"),
                [FLTCLASS_LINFIR] = N_("Linear FIR"),
                [FLTCLASS_STDIIR] = N_("Standard IIR") }
        };

        comboFilterClass = dlgNewComboOnTable (topWidget, table, &comboClassDesc);
    }

    /* action buttons */
    widget = gtk_button_box_new (GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top (widget, GUI_DIALOG_BORDER_WIDTH);
    gtk_widget_set_valign (widget, GTK_ALIGN_END);
    gtk_box_pack_start (GTK_BOX (boxDesignDlg), widget, TRUE, TRUE, 0);
    gtk_button_box_set_layout (GTK_BUTTON_BOX (widget), GTK_BUTTONBOX_SPREAD);

    button = dlgNewImageButton (
        GUI_BUTTON_LABEL_HELP_MSGSTR, GUI_BUTTON_IMAGE_HELP);
    gtk_container_add (GTK_CONTAINER (widget), button);
    gtk_widget_set_tooltip_text (button, _("Help"));
    gtk_widget_set_sensitive (button, PACKAGE_HELP_ENABLE);
    g_signal_connect ((gpointer) button, "clicked",
                      G_CALLBACK (designDlgHelp), comboFilterClass);

    button = dlgNewImageButton (
        GUI_BUTTON_LABEL_APPLY_MSGSTR, GUI_BUTTON_IMAGE_APPLY);
    gtk_container_add (GTK_CONTAINER (widget), button);
    gtk_widget_set_can_default (button, TRUE);
    g_signal_connect ((gpointer) button, "clicked",
                      G_CALLBACK (designDlgApply), comboFilterClass);
    gtk_widget_set_tooltip_text (button, _("Apply input data"));
    HOOKUP_OBJREF (topWidget, button, MAINDLG_OBJREF_BTN_APPLY);

    /* create right side (vertical) GtkBox used to display filter data */
    boxFilterDlg = gtk_box_new (GTK_ORIENTATION_VERTICAL, GUI_DIALOG_CHILD_VSPACING);
    gtk_box_pack_start (GTK_BOX (hbox), boxFilterDlg, TRUE, TRUE, 0);

    table = dlgNewTable (GUI_DIALOG_BORDER_WIDTH); /* gtk_table_new (2, 2, FALSE); */
    gtk_grid_set_column_homogeneous (GTK_GRID (table), TRUE);

    noRootsAnlys = pPrefs->flags & CFG_PREFS_FLAG_ANLYS_NOROOTS;

    if (noRootsAnlys)  /* NO roots calculation? */
    {
        gtk_box_pack_start (GTK_BOX (boxFilterDlg), table, TRUE, TRUE, 0);
    } /* if */
    else                   /* with roots display (and stability analsysis)? */
    {             /* create GtkPaned used to display roots and coefficients */
        GtkWidget *draw = rootsPlotCreate ();

        vpane = GTK_PANED (gtk_paned_new (GTK_ORIENTATION_VERTICAL));
#if GTK_CHECK_VERSION(3, 16, 0)
        gtk_paned_set_wide_handle (vpane, TRUE);
#endif
        gtk_box_pack_start (GTK_BOX (boxFilterDlg), GTK_WIDGET (vpane),
                            TRUE, TRUE, 0);

        widget = dlgNewFrame (_("<b>Roots</b>"), GUI_DIALOG_BORDER_WIDTH);
        gtk_container_set_border_width (GTK_CONTAINER (widget), GUI_DIALOG_BORDER_WIDTH);
        gtk_paned_pack1 (vpane, widget, FALSE, FALSE);
        gtk_container_add (GTK_CONTAINER (widget), draw);
        HOOKUP_OBJREF (topWidget, draw, DESIGN_DLG_OBJREF_DRAW_ROOTS);
        gtk_paned_pack2 (vpane, table, TRUE, TRUE);
    } /* else */

    widget = gtk_scrolled_window_new (NULL, NULL);
    gtk_grid_attach (GTK_GRID (table), widget, 1, 1, 1, 1);
    gtk_widget_set_hexpand (widget, TRUE);
    gtk_widget_set_vexpand (widget, TRUE);
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (widget),
                                    GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (widget),
                                         GTK_SHADOW_IN);

    treeDenominator = coeffCreateListView (&treeNumerator);
    gtk_container_add (GTK_CONTAINER (widget), GTK_WIDGET (treeDenominator));
    gtk_widget_set_tooltip_text (GTK_WIDGET (treeDenominator), _("Denominator coefficients"));

    widget = gtk_scrolled_window_new (NULL, NULL);
    gtk_grid_attach (GTK_GRID (table), widget, 0, 1, 1, 1);
    gtk_widget_set_hexpand (widget, TRUE);
    gtk_widget_set_vexpand (widget, TRUE);
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (widget), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type (GTK_SCROLLED_WINDOW (widget), GTK_SHADOW_IN);

    treeNumerator = coeffCreateListView (&treeDenominator);
    gtk_container_add (GTK_CONTAINER (widget), GTK_WIDGET (treeNumerator));
    gtk_widget_set_tooltip_text (GTK_WIDGET (treeNumerator), _("Numerator coefficients"));

    label = dlgNewLabel (_("<b>Numerator</b>"), GTK_ALIGN_FILL, NULL);
    gtk_grid_attach (GTK_GRID (table), label, 0, 0, 1, 1);
    gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);

    label = dlgNewLabel (_("<b>Denominator</b>"), GTK_ALIGN_FILL, NULL);
    gtk_grid_attach (GTK_GRID (table), label, 1, 0, 1, 1);
    gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);

    /* coefficients buttons (with some extra space above) */
    hbox = gtk_button_box_new (GTK_ORIENTATION_HORIZONTAL);
    gtk_box_set_spacing (GTK_BOX (hbox), GUI_DIALOG_CHILD_HSPACING);
    gtk_box_pack_start (GTK_BOX (boxFilterDlg), hbox, FALSE, FALSE, 0);
    gtk_widget_set_margin_top (hbox, GUI_DIALOG_BORDER_WIDTH);
    /* align buttons left/right border with roots/table boundaries */
    gtk_widget_set_margin_start (hbox, GUI_DIALOG_BORDER_WIDTH);
    gtk_widget_set_margin_end (hbox, GUI_DIALOG_BORDER_WIDTH);

    for (i = 0, pAction = mainDlgCoeffBtn;
         i < N_ELEMENTS (mainDlgCoeffBtn);
         i++, pAction++)
    {
        pAction->btn = dlgNewImageButton (gettext (pAction->label),
                                          pAction->stock);
        gtk_container_add (GTK_CONTAINER (hbox), pAction->btn);
        gtk_widget_set_sensitive (pAction->btn, FALSE);
        gtk_widget_set_tooltip_text (pAction->btn, gettext (pAction->tooltip));

        g_signal_connect ((gpointer) pAction->btn, "clicked",
                          G_CALLBACK (mainDlgCoeffAction), pAction);
    } /* for */

    /* statusbar with separator on top */
    widget = gtk_separator_new (GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_margin_top (widget, GUI_DIALOG_BORDER_WIDTH);
    gtk_box_pack_start (GTK_BOX (vbox), widget, FALSE, FALSE, 0);

    statusbar = gtk_statusbar_new ();
    gtk_box_pack_start (GTK_BOX (vbox), statusbar, FALSE, FALSE, 0);

    g_signal_connect ((gpointer) boxDesignDlg, "realize",
                      G_CALLBACK (designDlgBoxRealize),
                      NULL);
    g_signal_connect ((gpointer) comboFilterClass, "changed",
                      G_CALLBACK (designDlgOnFilterComboChanged),
                      NULL);

    gtk_window_add_accel_group (GTK_WINDOW (topWidget), accelGroup);
    gtk_widget_show_all (topWidget);
    gtk_widget_grab_focus (comboFilterClass);

    mainDlgRedraw (NULL);                              /* set initial state */

    if (!noRootsAnlys)
    {
        gtk_widget_get_preferred_size (boxDesignDlg, NULL, &size);
        gtk_paned_set_position (vpane, size.height / 2);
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


    ASSERT (topWidget != NULL);
    pFilter = dfcPrjGetFilter ();

    if ((pFilter != NULL) && /* roots calculation (stability anlys) enabled? */
        (HOOKUP_OBJFIND (topWidget, DESIGN_DLG_OBJREF_DRAW_ROOTS) != NULL))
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

    ASSERT (topWidget != NULL);

    gtk_widget_set_sensitive (
        HOOKUP_OBJFIND (topWidget, MAINDLG_OBJREF_TOOLBTN_SAVE), valid);
    gtk_widget_set_sensitive (
        HOOKUP_OBJFIND (topWidget, MAINDLG_OBJREF_MENU_FILE_SAVE), valid);
    gtk_widget_set_sensitive (
        HOOKUP_OBJFIND (topWidget, MAINDLG_OBJREF_MENU_FILE_SAVEAS), valid);
    gtk_widget_set_sensitive (
        HOOKUP_OBJFIND (topWidget, MAINDLG_OBJREF_MENU_FILE_EXPORT), valid);
    gtk_widget_set_sensitive (
        HOOKUP_OBJFIND (topWidget, MAINDLG_OBJREF_MENU_FILE_PRINT), valid);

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
    ASSERT (topWidget != NULL);

    designDlgRedraw (topWidget); /* update design view from current project */
    mainDlgUpdate ();              /* force update of other dialog elements */

    gtk_widget_grab_default (
        HOOKUP_OBJFIND (topWidget, MAINDLG_OBJREF_BTN_APPLY));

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
