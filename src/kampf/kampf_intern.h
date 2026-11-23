// kampf_intern.h - Paket kampf: was die beiden Regelwerke (kampf_md.cpp,
// kampf_oj.cpp) und der gemeinsame Teil (kampf.cpp) voneinander wissen.
#ifndef BHED_KAMPF_INTERN_H
#define BHED_KAMPF_INTERN_H

#include "bhed/kampf.h"

#include <memory>
#include <string>

namespace bhed::kampf_md {
[[nodiscard]] std::unique_ptr<KampfFigur> figur(const KampfRegeln& r, const KampfFigurWerte& w);
// KAMPF c1: G_MissileImpacted (g_missile.cpp:2121-2134 MD) und die Beine fuer G_Knockdown / SETANIM_LEGS (bhed/kampf.h)
[[nodiscard]] bool trefferSchmerzGesperrt(const std::string& beine, int beineTimer, const std::string& torso);
[[nodiscard]] bool hockAnim(const std::string& beine);
[[nodiscard]] bool radAnim(const std::string& beine);
}
namespace bhed::kampf_oj {
[[nodiscard]] std::unique_ptr<KampfFigur> figur(const KampfRegeln& r, const KampfFigurWerte& w);
}

#endif
