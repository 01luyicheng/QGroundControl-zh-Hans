/****************************************************************************
 *
 * (c) 2009-2024 QGROUNDCONTROL PROJECT <http://www.qgroundcontrol.org>
 *
 * QGroundControl is licensed according to the terms in the file
 * COPYING.md in the root of the source code directory.
 *
 ****************************************************************************/

#pragma once

#include <QtCore/QStringView>

#include "TileMath.h"

/// Experimental online-only mapping from WGS-84 logical tiles to native AMap source tiles.
///
/// This is deliberately not a datum switch: cameras, patch geometry, missions, picking,
/// terrain and offline enumeration keep using WGS-84. The returned key only selects the
/// provider tile used by TileImageSource for its URL and cache lookup.
namespace GcjImageryTileMapping {

inline constexpr char kOptInEnvironmentVariable[] = "QGC_EXPERIMENT_GCJ_IMAGERY";

/// Opt-in for local experiments, not a user-facing setting. Read when a TileImageSource
/// is constructed; "1" enables the mapping and every other value leaves it disabled.
[[nodiscard]] bool isOptInEnabled();

[[nodiscard]] bool isSupportedMapType(QStringView mapType);

/// Selects the native AMap tile containing the GCJ-02 position of the logical WGS tile's
/// center. This is a center-offset approximation, not a resampling correction: neighboring
/// logical tiles can select the same source tile, leaving duplication, seams and residual
/// pixel displacement. Returns logicalKey unchanged when disabled, unsupported or invalid.
///
/// Offline download and terrain code must not call this function.
[[nodiscard]] TileMath::TileKey physicalTileKey(QStringView mapType, const TileMath::TileKey& logicalKey, bool enabled);

}  // namespace GcjImageryTileMapping
