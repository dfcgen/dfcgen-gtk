/**
 * \file        filterSupport.c
 * \brief       Filter support functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */


/* INCLUDE FILES **************************************************************/

#include "mathMisc.h"
#include "filterSupport.h"
#include "filterResponse.h"

#include <string.h> /* memcpy() */


/* LOCAL FUNCTION DECLARATIONS ************************************************/

static int calcPolyRoots (MATHPOLY *poly);
static int checkPolyZ (MATHPOLY *poly, double zero);


/* LOCAL VARIABLE DEFINITIONS *************************************************/

static double sZeroCoeff = 1E-16;           /**< Zero coefficient threshold */


/* LOCAL FUNCTION DEFINITIONS *************************************************/


/* FUNCTION *******************************************************************/
/** The function calculates the roots of a polynomial. The function assumes
 *  that all coefficients \f$c_i\f$ in \p poly are based on the following
 *  representation in \e Z domain:
    \f[
    p(z)=c_n z^{-n} + c_{n-1} z^{-(n-1)}+ \cdots + c_2 z^{-2} + c_1 z^{-1} + c_0
    \f]
 *  If we substitute \f$w=z^{-1}\f$ it gives
    \f[
    p(w)=c_n w^n + c_{n-1} w^{n-1}+ \cdots + c_2 w^2 + c_1 w + c_0
    \f]
 *  In that sense the function first calculates the roots \f$w_i\f$, then it
 *  transforms all back into \f$z_i\f$. So the linear factor presentation of
 *  \f$p(z)\f$ by the help of \f$z_i\f$ is equivalent to the polynomial
 *  presentation in \e Z domain.
 *
 *  \param poly         Pointer to polynomial that holds the coefficients in
 *                      \p poly->coeff and gets the roots in \p poly->roots.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success,
 *                      else a failure indication from \ref flterr.
 ******************************************************************************/
static int calcPolyRoots (MATHPOLY *poly)
{
    int i;

    if (mathPolyCoeffs2Roots (poly) == 0)
    {
        for (i = 0; i < poly->degree; i++)
        {
            poly->root[i] = gsl_complex_inverse (poly->root[i]);
        } /* for */

        return FLTERR_NONE;
    } /* if */

    return FLTERR_FAIL_GENERIC;
} /* calcPolyRoots() */



/* FUNCTION *******************************************************************/
/** Checks a polynomial wrt. size of coefficients. If any coefficient is less
 *  than \p zero, then it will be set to 0.0 (and on leading coefficients the
 *  degree of polynomial adopted).
 *
 *  \param poly         Pointer to polynomial.
 *  \param zero         Maximum value a coefficients shall be treated as zero.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success
 *                      (polynomial unchanged), or a warning about tolerable
 *                      errors (polynomial changed, but still valid), else
 *                      a failure indication from \ref flterr.
 ******************************************************************************/
static int checkPolyZ (MATHPOLY *poly, double zero)
{
    int i, k, ret = FLTERR_NONE;
    int degree = poly->degree;

    for (i = degree; i >= 0; i--)
    {
        if (fabs (poly->coeff[i]) < zero)
        {
            --degree;
        } /* if */
        else
        {
            break;               /* break for loop if first valid coeff found */
        } /* else */
    } /* for */

    if (degree < 0)
    {
        DEBUG_LOG ("All coefficients of polynomial too small");
        return FLTERR_FAIL_COEFFS;
    } /* if */


    i = 0;

    while ((i <= degree) && (fabs (poly->coeff[i]) < zero))
    {                         /* search first valid coeff starting at index 0 */
        ++i;
    } /* while */


    if (i > 0)                           /* first coefficient(s) are invalid? */
    {
        if (i > degree)                                    /* that's too much */
        {
            DEBUG_LOG ("Coefficients check failure");
            return FLTERR_FAIL_COEFFS;
        } /* if */

        degree -= i;                                            /* shift down */

        for (k = 0; k <= degree; k++)
        {
            poly->coeff[k] = poly->coeff[k + i];
        } /* for */
    } /* if */


    if (degree != poly->degree)           /* realloc memory if degree changed */
    {
        poly->coeff = realloc (poly->coeff, (1 + degree) * sizeof(poly->coeff[0]));
        poly->root  = realloc (poly->root, GSL_MAX (1, degree) * sizeof(poly->root[0]));
        ret = FLTERR_WARN_COEFFS;
    } /* if */

    if ((poly->root == NULL) || (poly->coeff == NULL))
    {
        DEBUG_LOG ("Polynomial memory re-allocation has failed");
        return FLTERR_FAIL_NOMEM;
    } /* if */

    poly->degree = degree;

    return ret;
} /* checkPolyZ() */


/* EXPORTED FUNCTION DEFINITIONS **********************************************/



/* FUNCTION *******************************************************************/
/** Allocates memory space for a filter.
 *
 *  This function mallocs memory space for filter coefficients and roots based
 *  on the degree of numerator and denominator polynomial.
 *
 *  \param flt          Filter structure.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success,
 *                      else failure \ref flterr::FLTERR_FAIL_NOMEM "FLTERR_FAIL_NOMEM"
 ******************************************************************************/
int filterMalloc (FLTCOEFF *flt)
{
    if (mathPolyMalloc (&flt->num) != 0)
    {
        DEBUG_LOG ("Filter memory allocation failed (numerator)");
        return FLTERR_FAIL_NOMEM;
    } /* if */

    if (mathPolyMalloc (&flt->den) != 0)
    {
        mathPolyFree (&flt->num);
        DEBUG_LOG ("Filter memory allocation failed (denominator)");

        return FLTERR_FAIL_NOMEM;
    } /* if */

    flt->factor = 0.0;                      /* roots are not valid (so far) */
    return FLTERR_NONE;
} /* filterMalloc() */



/* FUNCTION *******************************************************************/
/** Duplicates a filter. This function mallocs memory space for filter
 *  coefficients and roots based on the degree of the source filter pointed by
 *  \p src. Then it copies the numerator and denominator polynomial to \p dest.
 *  Use function filterFree() to free all the new associated memory.
 *
 *  \param src          Source filter (input).
 *  \param dest         Destination filter (output).
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success,
 *                      else a failure indication from \ref flterr.
 ******************************************************************************/
int filterDuplicate (FLTCOEFF *dest, FLTCOEFF *src)
{
    int err;

    dest->f0 = src->f0;
    dest->num.degree = src->num.degree;
    dest->den.degree = src->den.degree;

    err = filterMalloc (dest);

    if (err != FLTERR_NONE)
    {
        return err;
    } /* if */

    memcpy (dest->num.coeff, src->num.coeff,
            (1 + src->num.degree) * sizeof(src->num.coeff[0]));
    memcpy (dest->den.coeff, src->den.coeff,
            (1 + src->den.degree) * sizeof(src->den.coeff[0]));
    memcpy (dest->num.root, src->num.root,
            src->num.degree * sizeof(src->num.root[0]));
    memcpy (dest->den.root, src->den.root,
            src->den.degree * sizeof(src->den.root[0]));

    return FLTERR_NONE;
} /* filterDuplicate() */


/* FUNCTION *******************************************************************/
/** Free's all memory space allocated for a filter.
 *
 *  \param flt          Filter structure.
 *
 *  \return             Nothing.
 ******************************************************************************/
void filterFree (FLTCOEFF *flt)
{
    mathPolyFree (&flt->num);
    mathPolyFree (&flt->den);
} /* filterFree() */



/* FUNCTION *******************************************************************/
/** Checks ability to implement a digital system/filter.
 *
 *  \param pFilter      Pointer to filter coefficients/roots.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success
 *                      (filter unchanged), or a warning about tolerable
 *                      errors (filter changed, but still valid), else
 *                      a failure indication from \ref flterr.
 ******************************************************************************/
int filterCheck (FLTCOEFF *pFilter)
{
    int err1 = checkPolyZ (&pFilter->num, sZeroCoeff);
    int err2 = checkPolyZ (&pFilter->den, sZeroCoeff);

    if (!(FLTERR_SUCCESS (err1) && FLTERR_SUCCESS (err2)))
    {
        pFilter->factor = 0.0;               /* roots are not valid anymore */
    }

    if (FLTERR_FAILURE (err1))  /* anything wrong with numerator polynomial? */
    {
        return err1;
    } /* if */

    if (!FLTERR_SUCCESS (err2)) /* wrong denominator polynomial (or changed)? */
    {
        return err2;
    } /* if */

    return err1;
} /* filterCheck() */



/* FUNCTION *******************************************************************/
/** Calculates the numerator/denominator filter roots.
 *
 *  \param pFilter      Pointer to filter coefficients/roots.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success,
 *                      else a failure indication from \ref flterr.
 ******************************************************************************/
int calcFilterRoots (FLTCOEFF *pFilter)
{
    int ret;

    ASSERT (pFilter != NULL);
    DEBUG_LOG ("Performing numerator/denominator roots calculation");

    ret = calcPolyRoots (&pFilter->num);

    if (ret == FLTERR_NONE)
    {
        ret = calcPolyRoots (&pFilter->den);

        if (ret == FLTERR_NONE)
        {
            pFilter->factor = pFilter->num.coeff[0] / pFilter->den.coeff[0];
        } /* if */
        else
        {
            pFilter->factor = 0.0;
        } /* else */
    }
    else
    {
        pFilter->factor = 0.0;
    }

    return ret;
} /* calcFilterRoots() */



/* FUNCTION *******************************************************************/
/** Checks (theoretical) stability of a filter.
 *
 *  \note  On demand (re-) calculates numerator/denominator roots.
 *
 *  \param pFilter      Pointer to filter coefficients.
 *
 *  \return             system stability indication, using values from \ref flterr
 *  \retval FLTERR_NONE             system is stable
 *  \retval FLTERR_WARN_UNSTABLE    system is \e not stable
 *  \retval FLTERR_FAILURE()        failed to determine stability
 ******************************************************************************/
int isFilterStable (FLTCOEFF *pFilter)
{
    int i, degree;
    gsl_complex *pRoot;

    ASSERT (pFilter != NULL);

    if (pFilter->factor == 0.0)
    {
        int err = calcFilterRoots (pFilter);

        if (err != FLTERR_NONE)
        {
            return err;
        } /* if */
    } /* if */

    pRoot = pFilter->den.root;
    degree = pFilter->den.degree;

    for (i = 0; i < degree; ++i, ++pRoot)
    {
        if (gsl_complex_abs (*pRoot) > 1.0)
        {
            return FLTERR_WARN_UNSTABLE;
        } /* if */
    } /* for */

    return FLTERR_NONE;
} /* isFilterStable() */


/* FUNCTION *******************************************************************/
/** Normalizes the coefficients of a filter. To perform that, it
 *  first modifies the denominator coefficients such that \f$den_0=1\f$ is
 *  ensured. At the second step it re-calculates the numerator coefficients.
 *
 *  \param pFilter      Pointer to filter.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success
 *                      (filter unchanged), or a warning about tolerable
 *                      errors (filter changed, but still valid), else
 *                      a failure indication from \ref flterr.
 ******************************************************************************/
int normFilterCoeffs (FLTCOEFF *pFilter)
{
    int i;

    double *pCoeff, normCoeff = pFilter->den.coeff[0];

    for (i = 0, pCoeff = pFilter->den.coeff;
         i <= pFilter->den.degree; ++i, ++pCoeff)
    {
        *pCoeff = mathTryDiv (*pCoeff, normCoeff);

        if (gsl_isinf (*pCoeff))
        {
            return FLTERR_FAIL_COEFFS;
        } /* if */
    } /* for */


    for (i = 0, pCoeff = pFilter->num.coeff;
         i <= pFilter->num.degree; ++i, ++pCoeff)
    {
        *pCoeff = mathTryDiv (*pCoeff, normCoeff);

        if (gsl_isinf (*pCoeff))
        {
            return FLTERR_FAIL_COEFFS;
        } /* if */
    } /* for */

    return filterCheck (pFilter);
} /* normFilterCoeffs() */


/* FUNCTION *******************************************************************/
/** Normalizes the magnitude of a filter. The function tries to normalize the
 *  transfer ratio (filter magnitude) at a given frequency. To perform that, it
 *  first modifies the denominator coefficients such that \f$den_0=1\f$ is
 *  ensured. At the second step it re-calculates the numerator coefficients in
 *  a way, that the magnitude response at the reference frequency is unity (1).
 *
 *  \param pFilter      Pointer to filter.
 *  \param f            Frequency (normalization point).
 *  \param refgain      Reference transfer ratio \f$H(2\pi f)\f$.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success
 *                      (filter unchanged), or a warning about tolerable
 *                      errors (filter changed, but still valid), else
 *                      a failure indication from \ref flterr.
 ******************************************************************************/
int normFilterMagnitude (FLTCOEFF *pFilter, double f, double refgain)
{
    double magnitude;

    int i, err = normFilterCoeffs (pFilter);

    if (FLTERR_FAILURE (err))
    {
        return err;
    } /* if */

    magnitude = filterResponseMagnitude (f, pFilter);

    if (gsl_isinf (magnitude))                    /* magnitude singularity? */
    {
        return FLTERR_FAIL_COEFFS;
    } /* if */

    magnitude = mathTryDiv (refgain, magnitude);

    if (gsl_isinf (magnitude))
    {
        return FLTERR_FAIL_COEFFS;
    } /* if */


    for (i = 0; i <= pFilter->num.degree; i++)    /* scale numerator coeffs */
    {
        pFilter->num.coeff[i] *= magnitude;
    } /* for */

    return filterCheck (pFilter);
} /* normFilterMagnitude() */



/* FUNCTION *******************************************************************/
/** Set general configuration option(s) for \e filterSupport software module.
 *
 *  \param zeroCoeff    zero coefficient(s) threshold
 *
 ******************************************************************************/
void filterSupportSetOptions (double zeroCoeff)
{
    sZeroCoeff = zeroCoeff;
} /* filterSupportSetOptions() */
