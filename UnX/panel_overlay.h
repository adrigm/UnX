#pragma once

#include "panel_state.h"

namespace unx { namespace panels {

void Install ();
bool Enabled ();
void Poll (const PadFrame& frame);

} }
