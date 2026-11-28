/**
 * \file        filterSupport.h
 * \brief       Filter support functions.
 * \copyright   Copyright (C) 2006-2026 Ralf Hoppe <ralf.hoppe@dfcgen.de>
 */

#ifndef FILTERSUPPORT_H
#define FILTERSUPPORT_H


/* INCLUDE FILES **************************************************************/

#include <errno.h>

#include "dfcgen.h"


#ifdef  __cplusplus
extern "C" {
#endif


/* GLOBAL MACRO DEFINITIONS ***************************************************/


/** \addtogroup flterr  Filter Synthesis Error Numbers
 *
 *  @{
 */
#define FLTERR_FAILURE(err)     ((err) > 0)            /* typ. POSIX errors */
#define FLTERR_WARNING(err)     ((err) < 0)
#define FLTERR_SUCCESS(err)     ((err) == 0)
#define FLTERR_TOLERABLE(err)   (!FLTERR_FAILURE(err))


#define FLTERR_NONE             0        /**< success (no error) indication */
#define FLTERR_FAIL_DIVIDE      EDOM         /**< failure: division by zero */
#define FLTERR_FAIL_INVAL       EINVAL /**< user input (dependency) failure */
#define FLTERR_FAIL_COEFFS      ERANGE  /**< something is wrong with coeffs */
#define FLTERR_FAIL_GENERIC     EFAULT /**< generic filter synthesis failure */
#define FLTERR_FAIL_NOMEM       ENOMEM           /**< out of memory failure */
#define FLTERR_FAIL_DLGMSG      (INT_MAX-1) /**< error dialog (shown already) */


#define FLTERR_WARN_COEFFS      -3   /**< warning: dropped coeffs near zero */
#define FLTERR_WARN_UNSTABLE    -4      /**< warning: system \em not stable */

/** @}
 */


/* EXPORTED FUNCTIONS *********************************************************/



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
    int filterMalloc (FLTCOEFF *flt);


/* FUNCTION *******************************************************************/
/** Free's all memory space allocated for a filter.
 *
 *  \param flt          Filter structure.
 *
 ******************************************************************************/
    void filterFree (FLTCOEFF *flt);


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
    int filterDuplicate (FLTCOEFF *dest, FLTCOEFF *src);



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
    int filterCheck (FLTCOEFF *pFilter);



/* FUNCTION *******************************************************************/
/** Calculates the numerator/denominator filter roots.
 *
 *  \param pFilter      Pointer to filter coefficients/roots.
 *
 *  \return             \ref flterr::FLTERR_NONE "FLTERR_NONE" on success,
 *                      else a failure indication from \ref flterr.
 ******************************************************************************/
int calcFilterRoots (FLTCOEFF *pFilter);



/* FUNCTION *******************************************************************/
/** Checks (theoretical) stability of a filter.
 *
 *  \note  On demand (re-) calculates numerator/denominator roots.
 *
 *  \param pFilter      Pointer to filter coefficients.
 *
 *  \return             system stability indication, using values from \ref flterr
 *  \retval FLTERR_NONE system is stable
 *  \retval FLTERR_WARNING() system is \em not stable
 *  \retval FLTERR_FAILURE() failed to determine stability
 ******************************************************************************/
int isFilterStable (FLTCOEFF *pFilter);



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
    int normFilterCoeffs (FLTCOEFF *pFilter);


/* FUNCTION *******************************************************************/
/** Normalizes the magnitude of a filter. The function trys to normalize the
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
    int normFilterMagnitude (FLTCOEFF *pFilter, double f, double refgain);


/* FUNCTION *******************************************************************/
/** Set general configuration option(s) for \em filterSupport software module.
 *
 *  \param zeroCoeff    zero coefficient(s) threshold
 *
 ******************************************************************************/
    void filterSupportSetOptions (double zeroCoeff);


#ifdef  __cplusplus
}
#endif


#endif /* FILTERSUPPORT_H */
