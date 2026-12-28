cmake_minimum_required(VERSION 3.16)

project(nodeditor_nodes_core VERSION 0.3.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Provides generate_export_header() for nodeditor_nodes_core_export.h.
# The module sets its own directory-scoped path variable, so it has to be
# included here and not only where another target happens to use it.
include(GenerateExportHeader)

# Windows: export all symbols so the plugin DLL can be loaded by QPluginLoader
if(WIN32)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

set(DEMO_CORE_GUI_LIBS)
if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    list(APPEND DEMO_CORE_GUI_LIBS

    )
endif()

# ── Plugin JSON metadata (generated from template) ──────────────────
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/NodeditorNodesCoreInterface.json.in"
    "${CMAKE_CURRENT_SOURCE_DIR}/NodeditorNodesCoreInterface.json"
    @ONLY
)

# ── Plugin infrastructure (root level) ──────────────────────────────
set(PLUGIN_SOURCES
    NodeditorNodesCoreInterface.cpp
    NodeditorNodesCoreInterface.h
    NodeditorNodesCoreObject.cpp
    NodeditorNodesCoreObject.h
)

# ── Sources: AudioSource ────────────────────────────────────────────
set(AUDIO_SOURCE_NODES
    Sources/AudioSource/AudioSourceDataModel.h
    Sources/AudioSource/AudioSourceDataModel.cpp
    Sources/AudioSource/MicCaptureWorker.h
    Sources/AudioSource/MicCaptureWorker.cpp
    Sources/AudioSource/AudioComboModel.h
    Sources/AudioSource/AudioComboModel.cpp
    # Obsolete audio models (migrated from old plugin)
    Sources/AudioSource/AudioSourceDataModelObsolete.h
    Sources/AudioSource/AudioSourceDataModelObsolete.cpp
    Sources/AudioSource/AudioWorkerObsolete.h
    Sources/AudioSource/AudioWorkerObsolete.cpp
    Sources/AudioSource/AudioStartStop.h
    Sources/AudioSource/AudioNodeQdevIoConnectorObsolete.h
    Sources/AudioSource/AudioNodeQdevIoConnectorObsolete.cpp
)

# ── Video nodes (core models only, no GUI widgets) ──────────────────
set(VIDEO_NODES
    Sources/Video/VideoCompat.h
    Sources/Video/CameraSourceNode.h
    Sources/Video/CameraSourceNode.cpp
    Sources/Video/VideoFileSourceNode.h
    Sources/Video/VideoFileSourceNode.cpp
    Sources/Video/StreamSourceNode.h
    Sources/Video/StreamSourceNode.cpp
    Sources/Video/StreamUrlValidator.h
    Sources/Video/StreamUrlValidator.cpp
    Sources/Video/VideoDisplayBackend.h
    # REQ-SW-PL-055: the display seam. Pure interface — no QWidget, no Q_OBJECT,
    # QWidget only forward-declared. VideoOutputNode in this plugin holds a
    # VideoDisplayWidget* and pushes frames through it every frame, so the
    # interface must be nameable from _core; the implementations
    # (VideoGLBlitWidget, VideoSoftwareWidget) live in _gui.
    Sources/Video/VideoDisplayWidget.h
    Sources/Video/VideoDisplayWidget.cpp
    # REQ-SW-PL-055: the core side of the Video Output UI seam. Plain
    # non-QObject interfaces, header-only, so VideoOutputNode can hold the UI
    # and be called back by it without linking QtWidgets and without moc.
    Sources/Video/IVideoOutputUi.h
    Sinks/Video/VideoOutputNode.h
    Sinks/Video/VideoOutputNode.cpp
    Sources/Video/VideoPerfBadge.h
    Sources/Video/VideoPerfBadge.cpp
    Sources/Video/VideoTransformOps.h
    Sources/Video/VideoTransformOps.cpp
    Sources/Video/VideoGLShaders.h
    Sources/Video/VideoEffectOps.h
    Sources/Video/VideoEffectOps.cpp
    Sources/Video/VideoEffectGLProcessor.h
    Sources/Video/VideoEffectGLProcessor.cpp
    Processing/Video/VideoEffectNode.h
    Processing/Video/VideoEffectNode.cpp
    Sources/Video/CustomShaderGLProcessor.h
    Sources/Video/CustomShaderGLProcessor.cpp
    Processing/Video/CustomShaderNode.h
    Processing/Video/CustomShaderNode.cpp
    Processing/Video/FrameSamplerNode.h
    Processing/Video/FrameSamplerNode.cpp
    Processing/Video/FrameWindowNode.h
    Processing/Video/FrameWindowNode.cpp
    # ── Generic typed container collector (REQ-SW-PL-112) ────────────────
    Processing/Generic/ArrayCollectorNode.h
    Processing/Generic/ArrayCollectorNode.cpp
    # ── Audio rate domain (REQ-SW-PL-092) ───────────────────────────────
    # Re-package / decimate / resample a SampledData stream. The DSP engines
    # live in DaqsterCommonLibrary (src/plugins/common/Dsp/); these files only
    # hold the stream glue (timebase, descriptor, per-channel engines) and the
    # one coefficient resolver both rate-changing nodes share.
    Processing/Audio/AudioDspSupport.h
    Processing/Audio/FilterResolver.h
    Processing/Audio/FilterResolver.cpp
    Processing/Audio/BlockResizerNode.h
    Processing/Audio/BlockResizerNode.cpp
    Processing/Audio/SampleDecimatorNode.h
    Processing/Audio/SampleDecimatorNode.cpp
    Processing/Audio/SampleResamplerNode.h
    Processing/Audio/SampleResamplerNode.cpp
    # Texture pool for GPU effect outputs (REQ-SW-PL-032 Issue #7) is NOT
    # compiled here: TexturePool::instance() is a process-wide singleton of GL
    # texture names, and a second copy in this .so would be a second pool —
    # exactly the duplication that made the pre-split build hand a texture back
    # to one pool while another still considered it live. It is defined once in
    # DaqsterCommonLibrary and linked below.
    # Common compute thread pool (REQ-SW-PL-039)
    ${DAQSTER_SOURCE_DIR}/src/plugins/common/Threading/ComputePool.cpp
)

# ── Optional OpenCV transforms ──────────────────────────────────────
option(DAQSTER_USE_OPENCV "Enable OpenCV-based video transform operations" ON)
find_package(OpenCV QUIET)
set(VIDEO_OPENCV_SOURCES)
set(VIDEO_OPENCV_DEFINITIONS)
set(VIDEO_OPENCV_INCLUDE_DIRS)
set(VIDEO_OPENCV_LINK_LIBRARIES)
if(DAQSTER_USE_OPENCV AND OpenCV_FOUND)
    message(STATUS "nodeditor_nodes_core: OpenCV ${OpenCV_VERSION} found — enabling OpenCV video transform operations")
    list(APPEND VIDEO_OPENCV_SOURCES Sources/Video/OpenCVTransforms.cpp)
    list(APPEND VIDEO_OPENCV_DEFINITIONS HAVE_OPENCV)
    list(APPEND VIDEO_OPENCV_INCLUDE_DIRS ${OpenCV_INCLUDE_DIRS})
    list(APPEND VIDEO_OPENCV_LINK_LIBRARIES ${OpenCV_LIBS})
else()
    message(STATUS "nodeditor_nodes_core: OpenCV not found or disabled — using the 8 base video transform operations")
endif()

# ── Optional libiio PlutoSDR node ───────────────────────────────────
# NOTE ON THE SIX OPTIONAL NODE FAMILIES BELOW (PlutoSDR, System Monitor,
# Gamepad, GPU Monitor, Jack Detect, Pcap): their *_SOURCES lists are NOT
# conditional, only their *_DEFINITIONS / *_INCLUDE_DIRS / *_LINK_LIBRARIES
# are. Every one of these translation units already guards its platform or
# third-party calls with #ifdef HAVE_* and degrades to a runtime error (or a
# no-op) when the dependency is missing, so the class must exist in the DLL
# unconditionally. Dropping the sources instead leaves the class undefined,
# and the consumers that reference it — this plugin's own node registry and
# the GUI plugin's NodeWidgetFactory — then fail to link. Linux tolerates that
# (undefined symbols in a shared object are resolved lazily at dlopen), but
# the Windows linker reports it as LNK2019/LNK1120. The node is still only
# *registered* when the HAVE_* macro is defined, so the node palette stays
# platform-correct; only the compiled surface is unconditional.
set(PLUTOSDR_SOURCES
    Sources/PlutoSdr/PlutoSdrEngine.h
    Sources/PlutoSdr/PlutoSdrEngine.cpp
    Sources/PlutoSdr/PlutoSdrModel.h
    Sources/PlutoSdr/PlutoSdrModel.cpp
)
set(PLUTOSDR_DEFINITIONS)
set(PLUTOSDR_INCLUDE_DIRS)
set(PLUTOSDR_LINK_LIBRARIES)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(IIO QUIET libiio)
endif()
if(NOT IIO_FOUND)
    find_package(libiio QUIET)
endif()
if(IIO_FOUND)
    message(STATUS "nodeditor_nodes_core: libiio ${IIO_VERSION} found — enabling PlutoSDR RX DAQ node")
    list(APPEND PLUTOSDR_DEFINITIONS HAVE_LIBIIO)
    list(APPEND PLUTOSDR_INCLUDE_DIRS ${IIO_INCLUDE_DIRS})
    if(TARGET IIO::IIO)
        list(APPEND PLUTOSDR_LINK_LIBRARIES IIO::IIO)
    else()
        list(APPEND PLUTOSDR_LINK_LIBRARIES ${IIO_LIBRARIES})
    endif()
else()
    message(STATUS "nodeditor_nodes_core: libiio not found — PlutoSDR RX DAQ node disabled")
endif()

# ── Optional System Monitor source node ─────────────────────────────
# Always compiled — see the note on the optional node families above.
set(SYSTEM_MONITOR_SOURCES
    Sources/SystemMonitor/SystemMonitorEngine.h
    Sources/SystemMonitor/SystemMonitorEngine.cpp
    Sources/SystemMonitor/SystemMonitorModel.h
    Sources/SystemMonitor/SystemMonitorModel.cpp
)
set(SYSTEM_MONITOR_DEFINITIONS)
if(NOT WIN32)
    message(STATUS "nodeditor_nodes_core: System Monitor source node enabled (Linux /proc + /sys)")
    list(APPEND SYSTEM_MONITOR_DEFINITIONS HAVE_SYSTEM_MONITOR)
else()
    message(STATUS "nodeditor_nodes_core: System Monitor source node disabled (Windows)")
endif()

# ── Optional Gamepad source node ────────────────────────────────────
# Always compiled — see the note on the optional node families above.
# GamepadEngine.cpp needs its Linux-only includes and poll()/open() bodies
# wrapped in #ifdef HAVE_GAMEPAD to build on Windows; see that file.
set(GAMEPAD_SOURCES
    Sources/Gamepad/GamepadEngine.h
    Sources/Gamepad/GamepadEngine.cpp
    Sources/Gamepad/GamepadModel.h
    Sources/Gamepad/GamepadModel.cpp
)
set(GAMEPAD_DEFINITIONS)
if(NOT WIN32)
    message(STATUS "nodeditor_nodes_core: Gamepad source node enabled (Linux joystick API)")
    list(APPEND GAMEPAD_DEFINITIONS HAVE_GAMEPAD)
else()
    message(STATUS "nodeditor_nodes_core: Gamepad source node disabled (Windows)")
endif()

# ── File Record sink + File Playback source ─────────────────────────
set(FILE_IO_NODES
    Sinks/FileRecord/FileRecordModel.h
    Sinks/FileRecord/FileRecordModel.cpp
    Sources/FilePlayback/FilePlaybackModel.h
    Sources/FilePlayback/FilePlaybackModel.cpp
)

# ── Network Source + Sink ───────────────────────────────────────────
set(NETWORK_NODES
    Sources/NetworkSource/NetworkSourceModel.h
    Sources/NetworkSource/NetworkSourceModel.cpp
    Sinks/NetworkSink/NetworkSinkModel.h
    Sinks/NetworkSink/NetworkSinkModel.cpp
    shared/NetworkFrame.h
    shared/IStoppable.h
    shared/IStartable.h
)

# ── Audio Sink (REQ-SW-PL-076, REQ-SW-PL-077) ────────────────────────
# The node model is a thin controller; AudioPlaybackEngine owns the one
# long-lived QAudioSink/QAudioOutput, the chosen format and the backpressure.
# AudioFormatBridge.h and shared/AudioResample.h are header-only and pure —
# they are listed so they are visible in the IDE and counted by
# check_core_widgets_free (no QtWidgets anywhere in this family).
#
# AudioSinkNode (WAV recorder) lives here too since REQ-SW-PL-077: it is not an
# AI node — it only needs SampledData, QFile and (for the deprecated
# playbackEnabled key) the same AudioPlaybackEngine.
set(AUDIO_SINK_NODES
    Sinks/Audio/AudioFormatBridge.h
    Sinks/Audio/AudioPlaybackEngine.h
    Sinks/Audio/AudioPlaybackEngine.cpp
    Sinks/Audio/AudioOutputNode.h
    Sinks/Audio/AudioOutputNode.cpp
    Sinks/Audio/AudioSinkNode.h
    Sinks/Audio/AudioSinkNode.cpp
    shared/AudioResample.h
)

# ── Optional NVML GPU Monitor source ────────────────────────────────
# Always compiled — see the note on the optional node families above.
set(GPU_MONITOR_SOURCES
    Sources/GpuMonitor/GpuMonitorEngine.h
    Sources/GpuMonitor/GpuMonitorEngine.cpp
    Sources/GpuMonitor/GpuMonitorModel.h
    Sources/GpuMonitor/GpuMonitorModel.cpp
)
set(GPU_MONITOR_DEFINITIONS)
set(GPU_MONITOR_INCLUDE_DIRS)
set(GPU_MONITOR_LINK_LIBRARIES)
find_library(NVML_LIBRARY NAMES nvidia-ml)
find_path(NVML_INCLUDE_DIR NAMES nvml.h)
if(NVML_LIBRARY AND NVML_INCLUDE_DIR)
    message(STATUS "nodeditor_nodes_core: NVML found — enabling GPU Monitor source node")
    list(APPEND GPU_MONITOR_DEFINITIONS HAVE_NVML)
    list(APPEND GPU_MONITOR_INCLUDE_DIRS ${NVML_INCLUDE_DIR})
    list(APPEND GPU_MONITOR_LINK_LIBRARIES ${NVML_LIBRARY})
else()
    message(STATUS "nodeditor_nodes_core: NVML not found — GPU Monitor source node disabled")
endif()

# ── Optional Jack-detect source ─────────────────────────────────────
# Always compiled — see the note on the optional node families above.
set(JACK_DETECT_SOURCES
    Sources/JackDetect/JackDetectEngine.h
    Sources/JackDetect/JackDetectEngine.cpp
    Sources/JackDetect/JackDetectModel.h
    Sources/JackDetect/JackDetectModel.cpp
)
set(JACK_DETECT_DEFINITIONS)
if(NOT WIN32)
    message(STATUS "nodeditor_nodes_core: Jack-detect source node enabled (Linux HDA /proc/asound)")
    list(APPEND JACK_DETECT_DEFINITIONS HAVE_JACK_DETECT)
else()
    message(STATUS "nodeditor_nodes_core: Jack-detect source node disabled (Windows)")
endif()

# ── Optional libpcap Packet Capture source ──────────────────────────
# Always compiled — see the note on the optional node families above.
# PcapEngine.h/.cpp already carry a void*-based fallback for the missing
# HAVE_PCAP case, so the class builds without libpcap.
set(PCAP_SOURCES
    Sources/Pcap/PcapEngine.h
    Sources/Pcap/PcapEngine.cpp
    Sources/Pcap/PcapModel.h
    Sources/Pcap/PcapModel.cpp
)
set(PCAP_DEFINITIONS)
set(PCAP_INCLUDE_DIRS)
set(PCAP_LINK_LIBRARIES)
if(WIN32)
    find_library(PCAP_LIBRARY NAMES wpcap Packet)
    find_path(PCAP_INCLUDE_DIR NAMES pcap.h)
else()
    find_library(PCAP_LIBRARY NAMES pcap)
    find_path(PCAP_INCLUDE_DIR NAMES pcap/pcap.h)
endif()
if(PCAP_LIBRARY AND PCAP_INCLUDE_DIR)
    message(STATUS "nodeditor_nodes_core: libpcap found — enabling Pcap Capture source node")
    list(APPEND PCAP_DEFINITIONS HAVE_PCAP)
    list(APPEND PCAP_INCLUDE_DIRS ${PCAP_INCLUDE_DIR})
    list(APPEND PCAP_LINK_LIBRARIES ${PCAP_LIBRARY})
else()
    message(STATUS "nodeditor_nodes_core: libpcap not found — Pcap Capture source node disabled")
endif()

# ── Displays: DAQ Display (core model only) ─────────────────────────
set(DAQ_DISPLAY_NODES
    Displays/DaqDisplay/DaqDisplayNode.h
    Displays/DaqDisplay/DaqDisplayNode.cpp
    # Migrated from old plugin
    Displays/GenericDisplay/GenericDisplayNode.h
    Displays/GenericDisplay/GenericDisplayNode.cpp
    Displays/AudioDisplay/AudioDisplayModelObsolete.h
    Displays/AudioDisplay/AudioDisplayModelObsolete.cpp
)

# ── Displays: node debug displays (REQ-SW-PL-090) ───────────────────
# Text / Image / FrameWindow displays: 1 input, 0 outputs, no widget here.
# They share DisplayRefreshDriver (the 30 Hz throttle + ComputePool key +
# CancelToken) so the timing/threading contract exists once, not three times.
set(DEBUG_DISPLAY_NODES
    Displays/DisplayRefresh/DisplayRefreshDriver.h
    Displays/DisplayRefresh/DisplayRefreshDriver.cpp
    Displays/TextDisplay/TextDisplayNode.h
    Displays/TextDisplay/TextDisplayNode.cpp
    Displays/ImageDisplay/ImageDisplayNode.h
    Displays/ImageDisplay/ImageDisplayNode.cpp
    Displays/FrameWindowDisplay/FrameWindowDisplayNode.h
    Displays/FrameWindowDisplay/FrameWindowDisplayNode.cpp
)

# ── Routing: Demux + Mux (obsolete) ─────────────────────────────────
set(ROUTING_NODES
    Routing/Demux/DemuxNodeObsolete.h
    Routing/Demux/DemuxNodeObsolete.cpp
    Routing/Mux/MuxNodeObsolete.h
    Routing/Mux/MuxNodeObsolete.cpp
    # GenericQDevIoConnectorObsolete is owned by node_editor_ide's
    # NodeEditorLibrary, but this plugin is configured *before* node_editor_ide
    # (root CMakeLists.txt), so that target does not exist yet and cannot be
    # linked here. Compile the translation unit directly instead, following the
    # same pattern used for ComputePool.cpp below.
    ${DAQSTER_SOURCE_DIR}/src/plugins/node_editor/node_editor_ide/NodeSupport/connectors/GenericQDevIoConnectorObsolete.cpp
    ${DAQSTER_SOURCE_DIR}/src/plugins/node_editor/node_editor_ide/NodeSupport/connectors/NodeDataModelToQIODeviceConnectorObsolete.cpp
    # QDevIoDisplayModelObsolete is needed by AudioDisplayModelObsolete and
    # AudioNodeQdevIoConnectorObsolete in this plugin. Compile it directly.
    ${DAQSTER_SOURCE_DIR}/src/plugins/node_editor/node_editor_ide/NodeSupport/display/QDevIoDisplayModelObsolete.cpp
    # XYSeriesIODeviceObsolete is needed by AudioDisplayModelObsolete and
    # AudioNodeQdevIoConnectorObsolete. Compile it directly.
    ${DAQSTER_SOURCE_DIR}/src/plugins/node_editor/node_editor_ide/NodeSupport/display/XYSeriesIODeviceObsolete.cpp
    # EventThreadPullObsolete and AudioFrameDecoder are needed by
    # AudioDisplayModelObsolete and AudioNodeQdevIoConnectorObsolete.
    ${DAQSTER_SOURCE_DIR}/src/plugins/node_editor/node_editor_ide/NodeSupport/threading/EventThreadPullObsolete.cpp
    ${DAQSTER_SOURCE_DIR}/src/plugins/node_editor/node_editor_ide/NodeSupport/decoders/AudioFrameDecoder.cpp
)

# ── Shared types ────────────────────────────────────────────────────
set(SHARED_TYPES
    shared/IStoppable.h
    shared/IStartable.h
    shared/NetworkFrame.h
)

# ── Built-in nodes (NumberSource, NumberDisplay, Modulo, ArithmeticLogic) ──
set(BUILTIN_SOURCE_NODES
    Sources/NumberSource/NumberSourceDataModel.h
    Sources/NumberSource/NumberSourceDataModel.cpp
)

set(BUILTIN_DISPLAY_NODES
    Displays/NumberDisplay/NumberDisplayDataModel.h
    Displays/NumberDisplay/NumberDisplayDataModel.cpp
)

set(BUILTIN_OPERATOR_NODES
    Operators/ModuloModel.h
    Operators/ModuloModel.cpp
    Operators/ArithmeticLogic/ExprParser.h
    Operators/ArithmeticLogic/ExprParser.cpp
    Operators/ArithmeticLogic/ArithmeticLogicModel.h
    Operators/ArithmeticLogic/ArithmeticLogicModel.cpp
)

# ── Embedded node widgets ───────────────────────────────────────────
# REQ-SW-PL-051: "headless = no canvas, NOT no widgets" (user decision,
# 2026-09-25). The node MODELS above live in this plugin and reference their
# widget classes directly, so the widget translation units must be compiled
# into this plugin as well — otherwise the plugin keeps undefined references
# and dlopen() fails, which silently disables every core node type.
# The GUI plugin keeps its own copies for the editor-side embedding.
#
# UPDATE (REQ-SW-PL-055): this list is now EMPTY. VideoGLBlitWidget was the
# last entry; it moved to nodeditor_nodes/gui and VideoOutputNode reaches
# it through IVideoOutputUi / IWidgetProvider instead of constructing it.
# UPDATE (REQ-SW-PL-056, 2026-10-08): the remaining deferrals are ALSO gone —
# VideoEffectNode's test-only QLabel and AudioDisplayModelObsolete's dead
# QStackedWidget include were removed, and the obsolete QDevIO display view
# (QDevioDisplayModelUiObsolete) moved to nodeditor_nodes/gui
# (Displays/ObsoleteAudioDisplay/). check_core_widgets_free.cmake now scans
# 120 TUs with an EMPTY allow-list — no widget include may return to core.
set(EMBEDDED_WIDGETS
)

# ── Use the Daqster plugin template ──────────────────────────────────
create_plugin(NodeditorNodesCore
    SOURCES
        ${PLUGIN_SOURCES}
        ${AUDIO_SOURCE_NODES}
        
        ${VIDEO_NODES}
        ${VIDEO_OPENCV_SOURCES}
        ${PLUTOSDR_SOURCES}
        ${SYSTEM_MONITOR_SOURCES}
        ${GAMEPAD_SOURCES}
        ${FILE_IO_NODES}
        ${NETWORK_NODES}
        ${AUDIO_SINK_NODES}
        ${GPU_MONITOR_SOURCES}
        ${JACK_DETECT_SOURCES}
        ${PCAP_SOURCES}
        ${DAQ_DISPLAY_NODES}
        ${DEBUG_DISPLAY_NODES}
        ${ROUTING_NODES}
        ${SHARED_TYPES}
        ${BUILTIN_SOURCE_NODES}
        ${BUILTIN_DISPLAY_NODES}
        ${BUILTIN_OPERATOR_NODES}
        ${EMBEDDED_WIDGETS}
    REQUIRES_LIBRARIES
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Charts
        Qt${QT_VERSION_MAJOR}::Multimedia
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::OpenGL
        QtNodesCore
        FrameworkCore
        # REQ-SW-PL-032: the single definition of TexturePool. Same pattern as
        # NodeEditorLibrary. Configured before this plugin (root CMakeLists.txt
        # adds src/plugins/common above the core plugins).
        DaqsterCommonLibrary
    COMPILE_DEFINITIONS
        ${VIDEO_OPENCV_DEFINITIONS}
        ${PLUTOSDR_DEFINITIONS}
        ${SYSTEM_MONITOR_DEFINITIONS}
        ${GAMEPAD_DEFINITIONS}
        ${GPU_MONITOR_DEFINITIONS}
        ${JACK_DETECT_DEFINITIONS}
        ${PCAP_DEFINITIONS}
    INCLUDE_DIRECTORIES
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${DAQSTER_SOURCE_DIR}/src/plugins/common
        ${DAQSTER_SOURCE_DIR}/src/frame_work/base/src/include
        ${DAQSTER_SOURCE_DIR}/src/frame_work/base/src/logging
        ${CMAKE_CURRENT_SOURCE_DIR}/Sources/AudioSource

        ${CMAKE_CURRENT_SOURCE_DIR}/Sources/Video
        ${CMAKE_CURRENT_SOURCE_DIR}/Sinks/Video
        ${CMAKE_CURRENT_SOURCE_DIR}/Processing/Video
        ${CMAKE_CURRENT_SOURCE_DIR}/Sources/SystemMonitor
        ${CMAKE_CURRENT_SOURCE_DIR}/Sources/Gamepad
        ${CMAKE_CURRENT_SOURCE_DIR}/Sources/Pcap
        ${CMAKE_CURRENT_SOURCE_DIR}/Sources/NumberSource
        ${CMAKE_CURRENT_SOURCE_DIR}/Displays/NumberDisplay
        ${CMAKE_CURRENT_SOURCE_DIR}/Operators
        ${CMAKE_CURRENT_SOURCE_DIR}/Operators/ArithmeticLogic
        ${CMAKE_CURRENT_SOURCE_DIR}/shared
        ${CMAKE_CURRENT_SOURCE_DIR}/Displays/DaqDisplay
        ${CMAKE_CURRENT_SOURCE_DIR}/Displays/FrameWindowDisplay
        ${VIDEO_OPENCV_INCLUDE_DIRS}
        ${PLUTOSDR_INCLUDE_DIRS}
        ${GPU_MONITOR_INCLUDE_DIRS}
        ${PCAP_INCLUDE_DIRS}
    LINK_LIBRARIES
        ${VIDEO_OPENCV_LINK_LIBRARIES}
        ${PLUTOSDR_LINK_LIBRARIES}
        ${GPU_MONITOR_LINK_LIBRARIES}
        ${PCAP_LINK_LIBRARIES}
)

# ── Output name must contain "plugin" substring ──────────────────────
if(TARGET NodeditorNodesCore)
    set_target_properties(NodeditorNodesCore PROPERTIES
        OUTPUT_NAME "NodeditorNodesCorePlugin"
    )
    # Windows: export all symbols from the plugin DLL
    if(WIN32)
        set_target_properties(NodeditorNodesCore PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    endif()

    # nodeditor_nodes_core_export.h is generated here and exposed publicly
    # so that NodeditorNodesGui receives DEMO_NODEDITOR_NODES_CORE_EXPORT
    # through its link to this plugin. WINDOWS_EXPORT_ALL_SYMBOLS alone does not
    # export the core classes that the GUI plugin references at link time.
    generate_export_header(NodeditorNodesCore
        BASE_NAME nodeditor_nodes_core
        EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/nodeditor_nodes_core_export.h
    )
    target_include_directories(NodeditorNodesCore
        PUBLIC
            ${CMAKE_CURRENT_BINARY_DIR}
    )

    if(TARGET NodeEditorLibrary)
        add_dependencies(NodeditorNodesCore NodeEditorLibrary)
    endif()
endif()