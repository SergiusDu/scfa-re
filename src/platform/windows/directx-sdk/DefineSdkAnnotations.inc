// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076

// The notes on parameters that the headers of the DirectX SDK of June 2010 are written with, and that the system layer,
// mingw-w64, does not define for C++: the C++ library uses __in, __out and __in_range as names of its own. So they are there
// only while such a header is read; UndefineSdkAnnotations.inc takes them away again. They mean nothing to a compiler.
#pragma push_macro("__in")
#pragma push_macro("__out")
#pragma push_macro("__in_range")
#pragma push_macro("__out_ecount_opt")
#ifndef __in
#define __in
#endif
#ifndef __out
#define __out
#endif
#ifndef __in_range
#define __in_range(low, high)
#endif
#ifndef __out_ecount_opt
#define __out_ecount_opt(count)
#endif
