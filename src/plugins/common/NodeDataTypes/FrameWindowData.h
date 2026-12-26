#pragma once

// REQ-SW-PL-112: FrameWindowData is migrated onto the generic typed container.
//
// Historically (REQ-SW-PL-086) this was a video-specific container holding
// `std::shared_ptr<VideoFrameData>` items and publishing the type id
// "frame-window". The generic `Array<T>` container (ArrayData) now carries
// that contract: a video window is just an `Array<VideoFrameData>`
// ("array:video-frame"), with the same shared_ptr/zero-copy semantics and
// timestamps. FrameWindowData stays as a thin aliasing name for existing code
// and tests — there is ONE container contract, not two.
#include "ArrayData.h"
#include "VideoFrameData.h"

using FrameWindowData = ArrayData;
