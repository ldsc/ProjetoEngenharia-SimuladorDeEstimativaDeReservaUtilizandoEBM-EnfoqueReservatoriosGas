#include "OilFilter.h"

bool OilFilter::isEmpty() const
{
    return country.trimmed().isEmpty()
        && type.trimmed().isEmpty()
        && status.trimmed().isEmpty()
        && !minAPI.has_value()
        && !maxAPI.has_value()
        && !minYear.has_value()
        && !maxYear.has_value();
}
