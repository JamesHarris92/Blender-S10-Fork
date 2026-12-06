/* SPDX-FileCopyrightText: 2026 Blender Authors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later */

/** \file
 * \ingroup draw_engine
 */

#pragma once

#include "GPU_shader_shared_utils.hh"

enum [[host_shared]] eImageDrawFlags : uint32_t {
  IMAGE_DRAW_FLAG_DEFAULT = 0u,
  IMAGE_DRAW_FLAG_SHOW_ALPHA = (1u << 0u),
  IMAGE_DRAW_FLAG_APPLY_ALPHA = (1u << 1u),
  IMAGE_DRAW_FLAG_SHUFFLING = (1u << 2u),
  IMAGE_DRAW_FLAG_DEPTH = (1u << 3u),
};
#ifndef GPU_SHADER
ENUM_OPERATORS(eImageDrawFlags)
#endif
