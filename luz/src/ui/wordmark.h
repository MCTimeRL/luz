// The Luz wordmark (brand/wordmark.py): one neon tube that writes "luz", and two sparks of light. The same shape is
// on GitHub, the pages and the release, so the game draws it from the same numbers (wordmark.inc).
#pragma once
#include <wrl/client.h>

#include "ui/neon.h"

namespace luz::ui {

// The tube as a geometry, the wordmark's 300 x 140 box scaled by K.
Microsoft::WRL::ComPtr<ID2D1PathGeometry> wordmarkTube(ID2D1Factory* f, float k);
// Bakes the wordmark WIDTH px wide: the tube in Luz's pink, the sparks in amber (S: the screen's scale for the glows).
// Both signs have the same box; draw them at the same place.
bool bakeWordmark(Gfx& g, float width, float s, Sign& tube, Sign& sparks);

}  // namespace luz::ui
