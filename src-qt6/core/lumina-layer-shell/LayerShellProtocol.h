//===========================================
//  Lumina-DE source code
//  Copyright (c) 2026, The Lumina Desktop Project
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Includes the generated wlr-layer-shell C bindings from C++.
//  The protocol names one request argument "namespace", which is a C++
//  keyword. The argument is renamed while the generated header is read,
//  so the vendored protocol file stays unmodified.
//===========================================
#ifndef LUMINA_LAYER_SHELL_PROTOCOL_H
#define LUMINA_LAYER_SHELL_PROTOCOL_H

#define namespace layer_namespace
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#undef namespace

#endif
