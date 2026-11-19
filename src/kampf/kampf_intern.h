// kampf_intern.h - Paket kampf: was die beiden Regelwerke (kampf_md.cpp,
// kampf_oj.cpp) und der gemeinsame Teil (kampf.cpp) voneinander wissen.
#ifndef BHED_KAMPF_INTERN_H
#define BHED_KAMPF_INTERN_H

#include "bhed/kampf.h"

#include <memory>

namespace bhed::kampf_md {
[[nodiscard]] std::unique_ptr<KampfFigur> figur(const KampfRegeln& r, const KampfFigurWerte& w);
}
namespace bhed::kampf_oj {
[[nodiscard]] std::unique_ptr<KampfFigur> figur(const KampfRegeln& r, const KampfFigurWerte& w);
}

#endif
