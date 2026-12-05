#pragma once

// Static/vendored build: no symbol visibility decoration is required.
// Consumers building miniz as a shared library may override this macro.
#ifndef MINIZ_EXPORT
#define MINIZ_EXPORT
#endif
