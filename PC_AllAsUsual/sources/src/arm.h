// ALL AS USUAL: the endless arm and the head that hangs upside down from the window frame
#pragma once
#include "canvas.h"

namespace AU {
constexpr float FRAME = 117.5f;                                // lower edge of the window frame, the same in every home
enum class Sleeve { STRIPES, WOOL };
struct Arm {
  int side = -1;                                               // which hand has let go of the frame
  void follow(float x0, float x, float dt);                    // changes hands only when the other side is clearly meant
  void draw(Canvas& c, float x0, float x, float y, bool grab, float t, Sleeve sleeve);
};
void hangingHead(Canvas& c, const char* face, float x, float hide, float bob, int gone);   // gone: the side whose hand is not on the frame, 0 for none
void hangingLady(Canvas& c, const char* face, float x, float hide);
}  // namespace AU
