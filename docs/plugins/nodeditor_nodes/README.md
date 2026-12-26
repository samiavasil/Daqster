# Nodeditor Nodes Plugin

Родител: [Plugins](../README.md) | [Architecture](../../Architecture/README.md) | [Node Editor](../../Architecture/node_editor/README.md)

## Преглед

INodeProvider плъгин, който доставя Audio, Video, Display и Routing нодове към Node Editor IDE. Това е основният доставчик на нодове за Daqster node editor-а.

**Локация:** `src/plugins/node_editor/nodeditor_nodes/core/` и `src/plugins/node_editor/nodeditor_nodes/gui/`
**Име на .so:** `libNodeditorNodesCorePlugin.so` (core) и `libNodeditorNodesGuiPlugin.so` (GUI) — REQ-SW-PL-051 раздели единия плъгин на два

> **Структура (REQ-SW-PL-060):** плъгинът следва конвенцията `<plugin>/{core,gui}` —
> `core/` е headless (модели/енджини, без `QWidget`), `gui/` държи `QWidget`-ите и
> `IWidgetProvider`. Дървото по-долу показва моделите; GUI widget-ите са в
> съответните `gui/` поддиректории. Пълният layout: [Core/GUI Split](../../Architecture/core-gui-split.md).

## Архитектура

```
nodeditor_nodes/
├── NodeditorNodesCoreInterface.{h,cpp}  # QPluginInterface — factory (core half)
├── NodeditorNodesCoreInterface.json     # Plugin metadata (core)
├── NodeditorNodesCoreObject.{h,cpp}     # QBasePluginObject + INodeProvider (core half)
├── NodeditorNodesGuiInterface.{h,cpp}   # QPluginInterface — factory (gui half)
├── NodeditorNodesGuiInterface.json      # Plugin metadata (gui)
├── NodeditorNodesGuiObject.{h,cpp}      # IWidgetProvider + NodeWidgetFactory (gui half)
├── Sources/
│   ├── AudioSource/                      # Аудио входни нодове (SampledData + obsolete QDevIO)
│   │   ├── AudioSourceDataModel.{h,cpp}  # SampledData mic — worker-thread capture (REQ-SW-PL-024)
│   │   ├── MicCaptureWorker.{h,cpp}      # Capture worker (moveToThread, QAudioSource + SampledData)
│   │   ├── AudioSourceDataModelObsolete.{h,cpp}  # Старият QDevIO mic (rename-only, работи)
│   │   ├── AudioWorkerObsolete.{h,cpp}   # Старият QDevIO capture worker
│   │   ├── AudioNodeQdevIoConnectorObsolete.{h,cpp}  # Старият QDevIO connector
│   │   ├── AudioSourceDataModelUI.{h,cpp}
│   │   ├── AudioSourceConfig.{h,cpp,ui}
│   │   ├── AudioComboModel.{h,cpp}
│   │   └── node_editor.qrc
│   └── Video/                            # Video нодове (VideoFrameData / "video-frame" flow)
│       ├── VideoCompat.h                 # Qt5/Qt6 multimedia compatibility shim
│       ├── CameraSourceNode.{h,cpp}
│       ├── VideoFileSourceNode.{h,cpp}
│       ├── StreamSourceNode.{h,cpp}
│       ├── StreamUrlValidator.{h,cpp}    # Stream URL валидация (http/https/rtsp)
│       ├── AudioBufferToSampled.h        # Audio buffer → SampledData glue (REQ-SW-PL-024)
│       ├── VideoOutputNode.{h,cpp}
│       ├── VideoGLBlitWidget.{h,cpp}     # Detached GL blit display widget (DAQSTER_GL_BLIT)
│       ├── VideoPerfBadge.{h,cpp}        # Perf badge/line форматър (REQ-SW-PL-027)
│       ├── VideoTransformOps.{h,cpp}     # Op engine (QImage + params → QImage)
│       ├── VideoGLShaders.h              # Споделени GLSL source builder-и (blit + effect)
│       ├── VideoEffectOps.{h,cpp}        # EffectSpec регистър (ефекти, REQ-SW-PL-028)
│       ├── VideoEffectGLProcessor.{h,cpp}# GPU backend (offscreen FBO, REQ-SW-PL-028)
│       ├── VideoEffectNode.{h,cpp}       # Един VideoEffect нод с комбо (REQ-SW-PL-028)
│       ├── CustomShaderGLProcessor.{h,cpp}# GPU backend за runtime GLSL (REQ-SW-PL-029)
│       ├── CustomShaderNode.{h,cpp}      # Custom shader нод (REQ-SW-PL-029)
│       ├── FrameSamplerNode.{h,cpp}      # Ресемплер (every-N / max-fps, REQ-SW-PL-030)
│       ├── FrameWindowNode.{h,cpp}       # Прозорец от кадри (full/everyFrame/interval, REQ-SW-PL-086)
│       └── OpenCVTransforms.cpp          # Само при HAVE_OPENCV
│   ├── Generic/                          # Генеричен контейнер (REQ-SW-PL-112)
│   │   └── ArrayCollectorNode.{h,cpp}    # N елемента от тип T → Array<T> (sliding/chunk/interval)
│   ├── Gamepad/                          # Gamepad input source (REQ-SW-PL-042)
│   │   ├── GamepadEngine.{h,cpp}         # Linux joystick API wrapper
│   │   ├── GamepadModel.{h,cpp}          # Source node model (SampledData domain="gamepad")
│   │   └── GamepadWidget.{h,cpp}         # Config UI (device path, poll rate, axes/buttons)
│   └── FilePlayback/                     # File Playback source (REQ-SW-PL-043)
│       ├── FilePlaybackModel.{h,cpp}     # Source node model (reads .sdf + .sdf.json, QTimer tempo)
│       └── FilePlaybackWidget.{h,cpp}    # Config UI (file path, Play/Stop, position/duration)
│   └── NetworkSource/                    # Network Source (REQ-SW-PL-044)
│       ├── NetworkSourceModel.{h,cpp}    # Source node model (UDP/TCP listener, MSSD framing)
│       └── NetworkSourceWidget.{h,cpp}   # Config UI (protocol, port, sampleRate, channels)
├── Sinks/
│   ├── Audio/                            # Audio Output sink (REQ-SW-PL-076)
│   │   ├── AudioOutputNode.{h,cpp}       # Sink node model (thin controller: config + save/load)
│   │   ├── AudioPlaybackEngine.{h,cpp}   # ONE long-lived QAudioSink/QAudioOutput, time-bounded queue
│   │   └── AudioFormatBridge.h           # SampledData descriptor → QAudioFormat + conversion
│   ├── FileRecord/                       # File Record sink (REQ-SW-PL-043)
│   │   ├── FileRecordModel.{h,cpp}       # Sink node model (writes raw bytes + JSON sidecar)
│   │   └── FileRecordWidget.{h,cpp}      # Config UI (file path, Start/Stop, bytes written)
│   └── NetworkSink/                      # Network Sink (REQ-SW-PL-044)
│       ├── NetworkSinkModel.{h,cpp}      # Sink node model (UDP/TCP sender, MSSD framing)
│       └── NetworkSinkWidget.{h,cpp}     # Config UI (protocol, host, port, Start/Stop)
├── shared/
│   └── NetworkFrame.h                    # MSSD wire framing helpers (REQ-SW-PL-044)
├── Displays/
│   ├── AudioDisplay/
│   │   └── AudioDisplayModelObsolete.{h,cpp}  # Старият QDevIO audio display (rename-only)
│   ├── DaqDisplay/
│   │   └── DaqDisplayNode.{h,cpp}        # Реален Qt Charts waveform + FFT (REQ-SW-PL-022/025)
│   ├── DisplayRefresh/
│   │   └── DisplayRefreshDriver.{h,cpp}  # 30 Hz throttle + ComputePool ключ + CancelToken (REQ-SW-PL-090)
│   ├── TextDisplay/
│   │   └── TextDisplayNode.{h,cpp}       # TextData → последен текст + броячи (REQ-SW-PL-090)
│   ├── ImageDisplay/
│   │   └── ImageDisplayNode.{h,cpp}      # ImageData → превю + метаданни (REQ-SW-PL-090)
│   ├── FrameWindowDisplay/
│   │   └── FrameWindowDisplayNode.{h,cpp} # FrameWindowData → метаданни + ≤4 миниатюри (REQ-SW-PL-090)
│   ├── NumberDisplay/
│   │   └── NumberDisplayDataModel.{h,cpp} # double / int / embedding (REQ-SW-PL-090 добавя embedding)
│   └── GenericDisplay/
│       └── GenericDisplayNode.{h,cpp}
└── Routing/
    ├── Demux/
    │   └── DemuxNodeObsolete.{h,cpp}     # Старият QDevIO demux (rename-only)
    └── Mux/
        └── MuxNodeObsolete.{h,cpp}       # Старият QDevIO mux (rename-only)
```

## Имплементирани интерфейси

### QPluginInterface — core half ( frame_work )
```
NodeditorNodesCoreInterface → QPluginInterface
  ├── Q_PLUGIN_METADATA(IID "Daqster.PlugIn.QPluginInterface")
  ├── CreatePluginInternal() → създава NodeditorNodesCoreObject
  └── m_PluginDescryptor:
        PLUGIN_NAME       = "NodeditorNodesCore"
        PLUGIN_TYPE       = APPLICATION_PLUGIN
        PLUGIN_TYPE_NAME  = "Node Providers"   ← групиране в PluginManager GUI
        PLUGIN_VERSION    = "0.3.2"
```

### QBasePluginObject — core half ( frame_work )
```
NodeditorNodesCoreObject → QBasePluginObject
  ├── Initialize()   → return true (няма GUI — само доставя нодове)
  └── DeInitialize() → логира унищожаване
```

### INodeProvider ( standalone interface )
```
NodeditorNodesCoreObject → INodeProvider
  └── registerNodes(registry) / registerNodesHeadless(registry)
        // Едно и също множество и в двата режима — всички модели са widget-free
        // (NodeditorNodesCoreObject.cpp; 28 безусловни + 6 условни = до 34)
        // Built-in (преместени от node_editor_ide)
        registry.registerModel<NumberSourceDataModel>("Sources/General")
        registry.registerModel<NumberDisplayDataModel>("Displays/General")
        registry.registerModel<ModuloModel>("Operators/General")
        registry.registerModel<ArithmeticLogicModel>("Operators/General")
        // Sources — video
        registry.registerModel<CameraSourceNode>("Sources/Video")
        registry.registerModel<VideoFileSourceNode>("Sources/Video")
        registry.registerModel<StreamSourceNode>("Sources/Video")
        // Sources — audio + obsolete
        registry.registerModel<AudioSourceDataModel>("Sources/Audio")
        registry.registerModel<AudioSourceDataModelObsolete>("Obsolete")
        // Sinks / Processing — video
        registry.registerModel<VideoOutputNode>("Sinks/Video")
        // Sinks — audio
        registry.registerModel<AudioOutputNode>("Sinks/Audio")        // един persistent sink (REQ-SW-PL-076)
        registry.registerModel<VideoEffectNode>("Processing/Video")   // един нод с комбо (REQ-SW-PL-028 AC 4)
        registry.registerModel<CustomShaderNode>("Processing/Video")  // runtime GLSL (REQ-SW-PL-029)
        registry.registerModel<FrameSamplerNode>("Processing/Video")
        registry.registerModel<FrameWindowNode>("Processing/Video")   // прозорец от кадри (REQ-SW-PL-086)
        registry.registerModel<ArrayCollectorNode>("Processing/General") // N елемента → Array<T> (REQ-SW-PL-112)
        // Файл I/O
        registry.registerModel<FilePlaybackModel>("Sources/File")     // cross-platform (REQ-SW-PL-043)
        registry.registerModel<FileRecordModel>("Sinks/File")         // cross-platform (REQ-SW-PL-043)
        // Мрежа
        registry.registerModel<NetworkSourceModel>("Sources/Network") // cross-platform (REQ-SW-PL-044)
        registry.registerModel<NetworkSinkModel>("Sinks/Network")     // cross-platform (REQ-SW-PL-044)
        // Displays (SampledData)
        registry.registerModel<DaqDisplayNode>("Displays/DAQ")
        registry.registerModel<GenericDisplayNode>("Displays/DAQ")    // legacy key "GenericDisplay"
        registry.registerModel<AudioDisplayModelObsolete>("Displays/DAQ")
        registry.registerModel<AudioDisplayAlias>("Displays/DAQ")     // legacy key "AudioDisplay"
        // Routing
        registry.registerModel<DemuxNodeObsolete>("Routing")
        registry.registerModel<MuxNodeObsolete>("Routing")
        registry.registerModel<DemuxNodeObsoleteAlias>("Routing")     // legacy key "DemuxNode"
        registry.registerModel<MuxNodeObsoleteAlias>("Routing")       // legacy key "MuxNode"
        // Условни (compile definitions)
        #ifdef HAVE_LIBIIO          PlutoSdrModel      → "Sources/SDR"
        #ifdef HAVE_SYSTEM_MONITOR  SystemMonitorModel → "Sources/System"
        #ifdef HAVE_GAMEPAD         GamepadModel       → "Sources/Gamepad"
        #ifdef HAVE_NVML            GpuMonitorModel    → "Sources/GPU"
        #ifdef HAVE_JACK_DETECT     JackDetectModel    → "Sources/Audio"
        #ifdef HAVE_PCAP            PcapModel          → "Sources/Network"
```

**INodeProvider е standalone интерфейс** — не наследява други Daqster интерфейси.
Открива се от `node_editor_ide` чрез `QPluginManager::instances(INodeProvider_IID)`.

## Доставени нодове

### Sources
| Нод | Категория | Описание |
|-----|-----------|----------|
| AudioSourceDataModel | Sources | Аудио вход (микрофон) — SampledData поток `{"sample","Sample"}`; каптурата е в dedicated worker thread, GUI нишката само пази последния `shared_ptr` и емитира `dataUpdated` |
| AudioSourceDataModelObsolete | Sources | Старият QDevIO аудио вход (rename-only, работи) — излъчва QDevIO byte-stream за legacy графите и benchmarking |
| PlutoSdrModel | Sources/SDR | **PlutoSDR RX DAQ нод** (REQ-SW-PL-040) — IQ стрийминг през libiio, `SampledData` с `domain="iq"` (I/Q int16 interleaved); опционална компилация (само с libiio) |
| SystemMonitorModel | Sources/System | **System Monitor source нод** (REQ-SW-PL-041) — Linux системна телеметрия от `/proc` + `/sys` (CPU/RAM/temp/network), `SampledData` с `domain="system"` (5 канала FLOAT32); Linux-only (HAVE_SYSTEM_MONITOR, `if(NOT WIN32)`) |
| GamepadModel | Sources/Gamepad | **Gamepad input source нод** (REQ-SW-PL-042) — чете оси + бутони от USB gamepad през Linux joystick API (`/dev/input/js0`), `SampledData` с `domain="gamepad"` (12 канала FLOAT32: 4 оси + 8 бутона); Linux-only (HAVE_GAMEPAD, `if(NOT WIN32)`) |
| FilePlaybackModel | Sources/File | **File Playback source нод** (REQ-SW-PL-043) — чете `*.sdf` + `*.sdf.json`, реконструира `SampledStreamDescriptor`, емитира `SampledData` на записания sample rate (QTimer-базирано темпо); cross-platform |
| NetworkSourceModel | Sources/Network | **Network Source нод** (REQ-SW-PL-044) — слуша на порт (UDP/TCP), приема MSSD frames, реконструира `SampledData` с UI-конфигурирания дескриптор (sampleRate, channels), емитира `dataUpdated(0)`; Start/Stop, статус bytes received; cross-platform |
| GpuMonitorModel | Sources/GPU | GPU Monitor (REQ-SW-PL-045) — чете NVIDIA GPU телеметрия през NVML и я емитира като `SampledData` (domain="gpu", 6 FLOAT32 канала: gpu_util/mem_used/gpu_temp_c/power_w/fan_pct/clock_mhz). Опционална зависимост (HAVE_NVML) — без NVML нодът не се компилира |
| JackDetectModel | Sources/Audio | Jack Detect (REQ-SW-PL-046) — следи състоянието на аудио jack-овете (headphone, mic, line-in) през HDA jack файловете в `/proc/asound/card*/codec#*/jack*` и емитира промените като `SampledData` (domain="jack", динамични FLOAT32 канали — по един на jack, стойности 0.0/1.0). Linux-only (HAVE_JACK_DETECT, `if(NOT WIN32)`) — на Windows нодът не се компилира |

### Sinks
| Нод | Категория | Описание |
|-----|-----------|----------|
| FileRecordModel | Sinks/File | **File Record sink нод** (REQ-SW-PL-043) — консумира `SampledData`, записва raw bytes във `*.sdf` + JSON sidecar `*.sdf.json`; Start/Stop запис, статус bytes written; cross-platform |
| NetworkSinkModel | Sinks/Network | **Network Sink нод** (REQ-SW-PL-044) — консумира `SampledData`, сериализира raw bytes в MSSD frame, изпраща по UDP/TCP; Start/Stop, статус bytes sent; cross-platform |
| AudioOutputNode | Sinks/Audio | **Audio Output нод** (REQ-SW-PL-076) — консумира `SampledData` и го свири на избраното изходно устройство с **един** дългоживеещ `QAudioSink` (Qt6) / `QAudioOutput` (Qt5). Устройство по стабилен `deviceId`, `isFormatSupported()` преди писане; форматът се договаря в три стъпки — форматът на източника, после **същата честота** с друг encoding (F32/S16/S32, без ресемплинг), и само при отказ на честотата → `preferredFormat()` + ресемплинг/микс/прекодиране (`AudioFormatBridge.h`); ресемплингът помни фаза/последен семпъл/брояч между блоковете (`AudioResample::RateConverter`, вж. секцията по-долу); underrun се брои и се вижда в статуса; опашка, ограничена по **време** (`maxQueuedMs`, дефолт 3000 ms, 500–10000): един блок не се дропи заради дължината си (едно изречение от TTS е един блок от 2.4–2.6 s; твърд таван **20 s** на блок — над VAD тавана от 15 s, за да не се реже VAD сегмент), дропи се най-старото само при реално натрупване и **никога блок, от който вече е изписано към устройството** (иначе се чува скок посред изречение — дропи се следващият); `bufferMs` (20–2000 ms) е само размерът на device буфера. Устройството се резолвва **веднъж** и се кешира (Qt5 изброява 71 ALSA устройства за 2.4–2.8 s). **Автоарм**: първият блок сам стартира playback (`setInData()` → `start()`), както `AudioSinkNode`; IDE-то не вика `start()` за `IStartable` нодове, затова ръчен старт не се изисква. Изричният `stop()` е „спри и не се вдигай сам" (`userStopped()`), а блоковете след него се трупат в опашката с едно `qCWarning` (`AudioOutput was stopped explicitly — N block(s) queued…`), брояч `blocksQueuedWhileStopped()` и статус `stopped · audio is queued, start to play`. Без устройство → no-op със статус. GUI: combo по `deviceId()`, volume, `bufferMs`, `enabled`, статус (английски текстове), плюс **вторичен** Start/Stop бутон (етикетът следва `isRunning()`, така че автоармнатият нод показва „Stop") |

### Displays
| Нод | Категория | Описание |
|-----|-----------|----------|
| NumberDisplayDataModel | Displays/General | **„Последна стойност" дисплей** — селектор `double` / `int` / `embedding`; за число показва `numberAsText()`, за `EmbeddingData` (REQ-SW-PL-090) — `dim · min · max · mean` и първите 8 компоненти. Числовите пътища са непроменени |
| TextDisplayNode | Displays/General | **Текстов дисплей** (REQ-SW-PL-090) — `TextData` → нищо. Последният текст (превю до 240 знака, цялото в tooltip) + брой блокове, брой знаци, редове, „преди N ms" |
| ImageDisplayNode | Displays/General | **Дисплей на картина** (REQ-SW-PL-090) — `ImageData` → нищо. Превю, смалено до 320×180 **на worker-а** (пълната картина никога не се задържа), + ширина×височина на източника, формат на пикселите, mime/model от `Meta`, „преди N ms" |
| FrameWindowDisplayNode | Displays/General | **Дисплей на кадров прозорец** (REQ-SW-PL-090) — `FrameWindowData` → нищо. Брой кадри, timestamps на първия/последния (+ разлика) и до 4 миниатюри. Миниатюрите се правят с `VideoFrameData::frameToImageScaled()` (чист CPU, безопасен от всяка нишка); GPU-резидентен кадър **не** се конвертира (`asImage()` е GL readback само за GUI нишката) — показва се като „metadata only — N frame(s) not CPU-convertible" |
| DaqDisplayNode | Displays/DAQ | **Каноничният SampledData дисплей** — реален Qt Charts waveform + FFT за всеки плъгин с sampled данни (audio/DAQ/сензори). v2 (REQ-SW-PL-025): физически decode (`decodeToPhysical`, `raw × amplitudeScale + amplitudeOffset`), unit оси от дескриптора (Time (s)/Hz + мерна единица), worker-притежаван N-секунден ring buffer (default 10 s) с FFT от опашката; per-card `mode` (normalized/physical) + `unitAxes`, backward-compatible save/restore |
| GenericDisplayNode | Displays/DAQ | Тънък alias на DaqDisplayNode (само name/caption) — legacy key "GenericDisplay" |
| AudioDisplayAlias | Displays/DAQ | Тънък alias на DaqDisplayNode (само name) — legacy key "AudioDisplay", консолидиран върху SampledData display-а |
| AudioDisplayModelObsolete | Obsolete | Старият QDevIO аудио дисплей (rename-only, registered `AudioDisplayObsolete`) — за стари QDevIO графи |
| QDevIoDisplayModelObsolete | Obsolete | Старият QDevIO display (rename-only, registered `QDevIoDisplayObsolete` + alias `QDevIoDisplay`) |

**Правило за дисплеите:** дисплеите са **консуматори** — 1 вход, 0 изхода, без
мутация на получените данни (само `const` достъп). Моделът живее в
`nodeditor_nodes/core` (без widget включвания, `embeddedWidget()` = `nullptr`),
тялото — в `nodeditor_nodes/gui`, вързано през `NodeWidgetFactory`. Тежкото
рендиране (смаляване на картина, миниатюри, статистика) минава през 30 Hz
throttle (`DisplayRefreshDriver`) и общия `ComputePool` (REQ-SW-PL-039); моделът
държи само това, което дисплеят показва, и го пуска веднага след паса.

### Routing
| Нод | Категория | Описание |
|-----|-----------|----------|
| DemuxNodeObsolete | Routing | Старият QDevIO demultiplexer (rename-only, registered `DemuxNodeObsolete` + alias `DemuxNode`) |
| MuxNodeObsolete | Routing | Старият QDevIO multiplexer (rename-only, registered `MuxNodeObsolete` + alias `MuxNode`) |

### Video
| Нод | Категория | Описание |
|-----|-----------|----------|
| CameraSourceNode | Sources/Video | Заснема кадри от локално camera устройство (избор на устройство + start/stop), емитира кадри — port 0 `VideoFrameData` (Qt6: zero-copy; Qt5: OWNED copy) |
| VideoFileSourceNode | Sources/Video | Възпроизвежда локален видео файл през `QMediaPlayer` + frame probe (browse + play/pause), емитира кадри — port 0 `VideoFrameData` (Qt6: zero-copy; Qt5: OWNED copy) + port 1 `SampledData` (audio) |
| StreamSourceNode | Sources/Video | Възпроизвежда HTTP/RTSP stream (URL поле + connect), емитира кадри — port 0 `VideoFrameData` (Qt6: zero-copy; Qt5: OWNED copy) + port 1 `SampledData` (audio) |
| VideoOutputNode | Sinks/Video | Live preview на входящите кадри — един вход (port 0 `VideoFrameData` → GPU display), zero-copy GPU път. Qt6: чекбокс „GPU display" (checked по подразбиране) → detached прозорец (`QVideoWidget` или GL blit при `DAQSTER_GL_BLIT=1`); unchecked → in-scene `QGraphicsVideoItem` в node-а (REQ-SW-PL-021). Qt5: checked → detached GL blit прозорец, unchecked → софтуерен QLabel. Pass-through изходен порт за output вериги. **Опционален вграден ефект комбо** (REQ-SW-PL-034): „No effect" по подразбиране + 11-те ефекта на `VideoEffectNode` (GPU/CPU по backend); при избран ефект GpuRgba кадрите се презентират с GL blit на Qt6 (Stage 2C, zero-copy `presentTexture`), а `presentYuvTexture` reuse-ва кешираните YUV текстури |
| VideoEffectNode | Processing/Video | Единен ефект нод с **комбобокс** за избор на ефект (brightness, contrast, grayscale, invert, sepia, channelSwap, flip, blur, gaussianBlur, canny, threshold) + параметри за избрания — върху `VideoFrameData`, GPU/CPU backend (REQ-SW-PL-028) |
| CustomShaderNode | Processing/Video | GPU-only runtime GLSL нод — Shadertoy-style `mainImage` contract, GLSL редактор + compile + error log + uniform контроли, port 0 in/out `VideoFrameData`, изисква хардуерен GL (REQ-SW-PL-029) |
| FrameSamplerNode | Processing/Video | Ресемплиране на `VideoFrameData` — всеки N-ти кадър или max FPS, zero-copy passthrough (REQ-SW-PL-030) |
| FrameWindowNode | Processing/Video | Входно семплиране — пази последните N кадъра (`window` 2…32) и ги публикува като един `FrameWindowData` блок, режими `full` / `everyFrame` / `interval`, zero-copy (REQ-SW-PL-086) |
| ArrayCollectorNode | Processing/General | Генеричен ограничен колектор — N елемента от тип `T` → един `ArrayData` (`array:<T>`), latch на типа от първия елемент, режими `sliding` / `chunk` / `interval`, размер 1…64, zero-copy, броячи, `ArrayCollectorWidget` (REQ-SW-PL-112) |

Всички Video нодове обменят данни от публичните shared NodeDataTypes (REQ-SW-PL-013). Източниковите нодове (`CameraSourceNode`, `VideoFileSourceNode`, `StreamSourceNode`) имат port 0 `VideoFrameData` ("video-frame", zero-copy); видео source-ите имат и port 1 `SampledData` (audio, appended last — REQ-SW-PL-022 AC 8). `VideoOutputNode` приема `VideoFrameData` и го дисплейва през GPU (вж. „Qt6 in-scene toggle" по-долу; Qt5: detached GL blit прозорец при `DAQSTER_GL_BLIT=1`). **Единственият *поточен* frame тип е `VideoFrameData`** — CPU обработката ползва lazy `VideoFrameData::asImage()` кеша. Отделно от него има `ImageData` (`"image"` / `"Image"`, един кадър, не поток; REQ-SW-PL-080) за генерирани/записани картинки: пренася се по `shared_ptr`, достъпът е по `const QImage&` и носи метаданни за възпроизводимост — той **не** е видео кадър и не се приема от тези нодове.

#### Qt6 in-scene GPU display toggle (REQ-SW-PL-021)

`VideoOutputNode` на Qt6 има видим чекбокс **„GPU display"** (checked по
подразбиране — запазва текущото detached поведение):

- **Checked (detached, default):** видеото се показва в отделен прозорец —
  native `QVideoWidget` (GPU, RHI swapchain) или GL blit прозорец при
  `DAQSTER_GL_BLIT=1` (debug override за стартиране).
- **Unchecked (in-scene):** видеото се рендерира **вътре в node-а** — в сцената
  се създава `QGraphicsVideoItem` като child на `NodeGraphicsObject`-а на node-а
  (позиция/размер = label area-та). Кадрите се подават през
  `VideoCompat::presentFrame(item->videoSink(), frame)` — GPU път без QImage
  копие (при SW decode Qt рендерира кадрите без QImage копие в приложението).
  Софтуерният `QLabel` път остава като automatic fallback.
- При toggle действието се прилага при следващия кадър — без crash, без загуба
  на видео; detached прозорците се затварят веднага при unchecked, in-scene
  item-ът се трие при checked/дисконект.
- **Headless dev driver:** `DAQSTER_SCENE_VIDEO=1` + `DAQSTER_AUTOSTART_VIDEO=1`
  автоматично uncheck-ва чекбокса (in-scene режим) за безглава проверка.
- Qt5 пътищата са непроменени: checked → detached GL blit, unchecked → софтуерен
  QLabel.

> **Преномерация (NV12-direct, 2026-08-13):** на Qt5 източниковите нодове и
> `VideoOutputNode` вече имат същата топология като Qt6 — port 0 е
> "video-frame", а image портът беше port 1 (беше port 0 на Qt5). Стари saved Qt5
> графи, които свързват source port 0 (беше "image") с ImageData консуматор,
> **загубиха връзката** и трябваше да се пресвържат към новия image порт (1).
> Причина: Qt5 сега транспортира OWNED NV12/YUV420P копия (`VideoCompat::frameToOwnedFrame`),
> така че `VideoFrameData` не е вече Qt6-only.
>
> **Фаза 3 (2026-08-26, REQ-SW-PL-032):** image портът е **премахнат изцяло** —
> източниковите нодове емитират само `VideoFrameData` (port 0) + `SampledData`
> (port 1, audio), `VideoOutputNode` приема само `VideoFrameData`, а типът
> `ImageData` е изтрит. **Saved-graph последица:** стари графи, които свързват
> image порт (port 1 на source / port 1 на output) с `ImageData` консуматори
> (напр. `VideoTransformNode`), **няма да се заредят** — `VideoTransformNode` е
> премахнат (заменен от `VideoEffectNode`), image edges-ите отпадат (type
> mismatch), и графите трябва да се пресвържат към `VideoFrameData` вериги
> (source → `VideoEffectNode` → output).

#### VideoTransformNode — премахнат (REQ-SW-PL-032, Фаза 3)

`VideoTransformNode` (REQ-SW-PL-019) беше **премахнат на 2026-08-26** — заменен
от `VideoEffectNode` (REQ-SW-PL-028), който покрива всичките му операции върху
`VideoFrameData`. Операционният engine (`VideoTransformOps.{h,cpp}`) и OpenCV
функциите (`OpenCVTransforms.cpp`) **остават** — `VideoEffectOps` ги ползва за
CPU ефектите. Стари saved графи с `"VideoTransform"` registry ключ **няма да се
заредят**; пресвържете ги към `VideoEffect` (комбо = същата операция).

#### VideoEffectNode — един нод с комбобокс, GPU/CPU backend (REQ-SW-PL-028)

`VideoEffectNode` е видео ефект нод с **runtime-избран backend по ефект**.
Ефектът се избира от **комбобокс** (комбо + `QStackedWidget`) — **един нод
тип**, не отделни subclass-а (решение 2026-08-25, REQ-SW-PL-028 AC 4). Работи
върху `VideoFrameData` (port 0 in / port 0 out) — не тригерира lazy `asImage()`
освен при CPU обработка.

- **`EffectSpec`** (`VideoEffectOps.{h,cpp}`) — описание на ефекта: id,
  displayName, backend (`CpuOnly` / `GpuOrCpu`), CPU функция (делегира на
  `VideoTransformOps`) и опционален GLSL body за GPU backend-а. EffectSpec-ите
  остават — комбобоксът избира между тях (REQ-SW-PL-028 AC 5).
- **Ефекти (11):** brightness, contrast, grayscale, invert, sepia, channelSwap,
  flip, **blur** (box blur, radius 0..10), **gaussianBlur** (OpenCV, kernel
  1..31), **canny** (OpenCV, low/high 0..255), **threshold** (OpenCV, value
  0..255) — последните три са `CpuOnly` и налични само при `HAVE_OPENCV`
  (REQ-SW-PL-028, добавени 2026-08-26). Това покрива всички операции на
  премахнатия `VideoTransformNode`.
- **UI:** комбо с displayName-ите на ефектите + суфикс за backend-а
  ((GPU)/(CPU), по `EffectSpec::Backend`) + `QStackedWidget` с по една
  страница параметри за ефект (brightness slider −100..+100, contrast slider
  0..200%, blur radius slider, gaussian kernel slider, canny/threshold sliders,
  flip combo horizontal/vertical, info label за grayscale/invert/
  sepia/channelSwap). `setEffect(id)` избира по id (непознат id → индекс 0);
  `save()`/`load()` персистират `"effect"` = id + параметрите
  с clamp-ове — форматът е **backward compatible** със старите графи.
- **Deprecated aliases (премахнати 2026-08-26):** 7-те alias нода
  (`VideoEffectBrightnessNode`, `VideoEffectContrastNode`,
  `VideoEffectGrayscaleNode`, `VideoEffectInvertNode`, `VideoEffectSepiaNode`,
  `VideoEffectChannelSwapNode`, `VideoEffectFlipNode`) бяха **премахнати** по
  решение на потребителя — стари saved графи, които реферират тези registry
  ключове, **вече няма да се зареждат**; единственият регистриран ефект нод е
  `VideoEffect` (с комбобокс).
- **Backend избор (runtime):** `CpuOnly` ефекти вървят на CPU навсякъде;
  `GpuOrCpu` ефекти вървят на GPU когато има хардуерен GL и падат на CPU
  иначе (включително при не-NV12/YUV420P формат на кадъра).
- **`VideoEffectGLProcessor`** — GPU backend: собствен `QOpenGLContext` +
  `QOffscreenSurface`, компилира `buildVertexSource` +
  `buildEffectFragmentSource` (от `VideoGLShaders.h`), upload-ва Y/U/V
  plane-овете с `GL_UNPACK_ROW_LENGTH = bytesPerLine`, рендерира в
  `QOpenGLFramebufferObject` с размера на кадъра и чете резултата с
  `toImage()` (вграден вертикален флип). `hasHardwareGL()` различава
  хардуерен GL от `llvmpipe`/`softpipe`/`SwiftShader` (lazy кеширано).
- **RGBA input orientation (2026-08-28, REQ-SW-PL-032):** FBO-произведените
  RGBA текстури (изход на предишен ефект) са bottom-up — processor-ът ги
  семплира с **flipped-v quad** (`kQuadVerticesFbo`, v' = 1 − v) при
  `input.rgba`, огледално на display path-а (`VideoGLBlitWidget`). Без това
  even-length GPU ефект вериги (2 ефекта) се показваха вертикално обърнати;
  single effect (YUV input, top-down) остава непроменен.
- **Texture pool (2026-08-28, REQ-SW-PL-032 Issue #7):** изходните RGBA
  текстури идват от `TexturePool` (`src/plugins/common/GL/TexturePool.{h,cpp}`)
  — `acquire(w,h)` reuse-ва свободна текстура (при смяна на резолюцията
  преоразмерява storage-а на същия texture name), `release(tex)` я връща в
  pool-а. `VideoFrameData::fromTexture()` приема опционален release callback
  (shared_ptr към pool-а), който се вика при унищожаване на frame-а вместо
  `glDeleteTextures` — **без per-frame glGenTextures/glDeleteTextures** в
  ефект пътя. Без callback поведението остава delete-по подразбиране.
- **`CustomShaderGLProcessor`** — същият orientation fix: custom pass-ът
  семплира bottom-up RGBA (pre-pass intermediate или RGBA input) с flipped-v
  quad, така че единичен CustomShaderNode pass стои прав; YUV→RGBA pre-pass
  семплира top-down YUV input със стандартния quad. Изходните текстури също
  идват от `TexturePool`.
- **GLSL ефекти:** brightness (`rgb + u_brightness`), contrast
  (`(rgb − 0.5) * u_contrast + 0.5`), grayscale (dot luminance), invert,
  sepia (mat3 multiply), channelSwap (`rgb.bgr`), flip (празен body — флипът
  става през **двата** uniform-а `u_flipX` (хоризонтален) и `u_flipY`
  (вертикален), които обръщат texture coordinate-а — `VideoEffectGLProcessor.cpp:204-209`;
  CPU пътят ползва horizontal/vertical combo).
- **Lazy QImage кеш (REQ-SW-PL-032):** CPU пътят ползва `VideoFrameData::asImage()`
  — конверсията става най-много веднъж на кадър и се споделя между всички
  CPU консуматори (fan-out).
- **Smoke driver:** `DAQSTER_AUTOSTART_EFFECT=<effectId>` добавя един
  `VideoEffect` нод и задава ефекта през `load()` (същият път като saved
  граф) между source и output в `autoStartVideo()`.

#### FrameSamplerNode — ресемплиране (REQ-SW-PL-030)

`FrameSamplerNode` е отделен нод за ресемплиране на video кадри
(`VideoFrameData` port 0 in / port 0 out):

- **Режими:** „Every N-th frame" (N = 1..1000) или „Max FPS" (1..120) —
  избираемо от combo + QSpinBox.
- **Zero-copy, fan-out:** при pass нодът предава **същия**
  `shared_ptr<VideoFrameData>` (ref-count bump) — без QImage конверсия, без
  копие на frame-а; ресемплираният кадър стига до всички консуматори.
- **Lazy конверсия:** нодът работи върху frame-а, никога не вика
  `asImage()`/`frameToImage()`.
- **Gate:** EveryNth → `++counter; pass = (N <= 1) || (counter % N == 0)`;
  MaxFps → таймер стартира на първи кадър, `pass = elapsed >= 1e9 / maxFps`,
  при pass `restart()`. При не-pass кадърът се изпуска без emit.
- **Smoke driver:** `DAQSTER_AUTOSTART_SAMPLER=1` вмъква FrameSampler между
  source (или effect) и output в `autoStartVideo()`.

#### FrameWindowNode — прозорец от кадри (REQ-SW-PL-086)

`FrameWindowNode` е входното семплиране: omni/vision нодът **не събира кадри
сам**, а получава цял прозорец наведнъж. Вход port 0 `VideoFrameData`, изход
port 0 `Array<VideoFrameData>` (`"array:video-frame"`; `FrameWindowData` е тънък
алиас на `ArrayData`, REQ-SW-PL-112).

- **Прозорец:** последните `window` кадъра (2…32, по подразбиране 4) с техните
  arrival timestamps (`ArrayData::Item { shared_ptr<NodeData>, timestampMs }`).
- **Режими (`emitMode`):** `full` — emit само когато прозорецът се напълни, после
  плъзга и emit-ва на всеки нов кадър; `everyFrame` — emit на всеки кадър (и
  частичен прозорец); `interval` — най-много веднъж на `intervalMs` (по
  подразбиране 1000 ms; първият кадър emit-ва веднага).
- **Zero-copy:** `ArrayData::Item::data` е **същият**
  `std::shared_ptr<VideoFrameData>`, който източникът е произвел — без копие на
  пиксели и без `asImage()`.
- **Null вход:** изчиства прозореца и emit-ва `dataInvalidated(0)`.
- **Типът:** `src/plugins/common/NodeDataTypes/FrameWindowData.h` е `using
  FrameWindowData = ArrayData;` (един контейнерен договор, не два);
  `items()`, `isEmpty()`, `count()`, `firstTimestampMs()`, `lastTimestampMs()`;
  копирането е изтрито, преносът е по `shared_ptr`.
- **Persist:** `emitMode`, `window`, `intervalMs` в `save()`/`load()`.
- **Widget:** `FrameWindowWidget` (GUI плъгина) — mode combo + два QSpinBox-а;
  моделът е widget-free (REQ-SW-PL-051).

### ArrayData и ArrayCollectorNode — генеричен контейнер (REQ-SW-PL-112)

Публичният типизиран контейнер `ArrayData` (`src/plugins/common/NodeDataTypes/ArrayData.h`,
канонично в публичното repo `daqster`, без промяна в `nodeeditor`) обобщава
`FrameWindowData` (вече тънък `using` алиас): носи `elementType` +
`QVector<Item{shared_ptr<NodeData>, timestampMs}>`, ограничен размер и zero-copy
(само shared_ptr броячи). Типът е
елементо-типизиран: `"array:<elementTypeId>"` (напр. `"array:video-frame"`,
`"array:image"`), така че `Array<video-frame>` не може да се върже към `Array<image>`.

- **Auto-wrap в графа:** `Daqster::ArrayGraphModel` (`src/plugins/common/Scene/ArrayGraphModel.h`)
  наследява `QtNodes::DataFlowGraphModel` за `HeadlessEngine` и `ChatGraphModel`,
  допуска изход `T` → вход `Array<T>` (или latch-нат празен вход) и опакова
  скалара в `ArrayData` с 1 елемент в `setPortData()`. Обратното `Array<T>` → `T` е
  забранено. Така `VideoFrameData` източник се закача директно към вход
  `array:video-frame` без междинен нод; N кадъра минават през колектора.
- **`ArrayCollectorNode`** (`Processing/General`): вход `T`, изход `Array<T>`;
  `size` 1…64 (по подразбиране 4), `mode`:
  - `sliding` (по подразбиране) — пази последните N; излъчва при запълване и на
    всеки нов елемент (drop-oldest, bounded);
  - `chunk` — събира N → излъчва веднъж → изчиства;
  - `interval` — най-много веднъж на `intervalMs` (първият елемент излъчва
    веднъж, после gate-ът се отваря след интервала), буферът пак се плъзга.
  Елементният тип по подразбиране е празен и се **latch-ва от първия
  пристигнал елемент**; може да се избере и явно с `elementTypeId`/
  `elementTypeName` през `onElementTypeChanged()`, `load()` или `ArrayCollectorWidget`.
  Изходният блок носи `maxItems() == size`.
- **Наблюдаемост (IDEA-003):** `collectedCount()`, `emittedCount()`,
  `droppedCount()`, `bufferedCount()`; буферът никога не расте над `size` и
  бавен консуматор не блокира източника.
- **Null/грешен тип вход:** изчиства буфера и излъчва `dataInvalidated(0)`.
- **Persist:** `elementTypeId`, `elementTypeName`, `size`, `mode`, `intervalMs`.

## AudioSource — SampledData миграция (REQ-SW-PL-024)

Mic пътят мигрира от QDevIO byte-stream към SampledData. Нов нод заема името
`AudioSourceDataModel` (registered name `AudioSource`); старият QDevIO mic е
преименуван на `AudioSourceDataModelObsolete` (registered name `AudioSourceObsolete`)
и остава работещ — основата за benchmarking старо vs ново.

### SampledData порт (новият нод)

- Един изходен порт, тип `{"sample","Sample"}` (от `SampledData().type()`).
- `outData()` връща най-новото `shared_ptr<SampledData>` (member `m_lastData`).
- **Един изход, няколко консуматора** — `portConnectionPolicy()` дава
  `Out = Many` (и `In = One`); `onOutPortDataUpdated` подава **същия**
  `shared_ptr` на всеки вход, тоест разклонението е без копие. Нодът брои
  връзките си и заснема, докато `count > 0`, така че последното разкачване
  спира микрофона. Същото важи за полерите `Pcap`/`JackDetect`/`GpuMonitor`.
- **Няма остатък от QDevIO** в новия нод.

### Threading — dedicated worker thread

- `MicCaptureWorker` QObject (queued slots `startCapture` / `stopCapture` /
  `setCaptureEnabled` / `updateDevice`) е `moveToThread`-нат в модел-притежаван
  `QThread` (`AudioSourceCaptureThread`).
- `QAudioSource`/`QAudioInput` се създава **в worker нишката**; `readyRead` →
  `readAll()` (PCM raw) → `AudioBufferToSampled::descriptorFromFormat` + wrap в
  `shared_ptr<SampledData>` → queued сигнал `samplesReady` → модела (GUI).
- Ако изходът не е свързан, worker-ът **дренира и не wrap-ва** (`m_connected`
  atomic, сетван през queued `setCaptureEnabled` от `outputConnectionCreated/Deleted`).
- GUI нишката прави само: keep-latest, `dataUpdated(0)`, UI wiring. Няма mutex за
  данните — SampledData се произвежда изцяло в worker нишката и се предава по
  shared_ptr (atomic refcount).
- Stop: queued `stopCapture` → `QAudioSource::stop()`. Деструктор:
  `m_thread->quit(); m_thread->wait();` — worker-ът се изтрива през
  `QThread::finished` → `deleteLater`.

### UI (споделен)

`AudioSourceDataModelUI` (Start/Stop, device/format контроли) е общ за двата нода.
Типът `AudioSourceDataModelUI::StartStop` (ASDM_STOP/ASDM_START/ASDM_RELOAD) е
дефиниран в UI header-а; сигналите `Start` и `ChangeAudioConnection` на новия нод
се маршрутизират към worker-а през queued слотове.

### Obsolete rename таблица

| Старо име | Ново име |
|-----------|----------|
| `AudioSourceDataModel` (QDevIO) | `AudioSourceDataModelObsolete` (registered `AudioSourceObsolete`) |
| `AudioWorker` | `AudioWorkerObsolete` |
| `AudioNodeQdevIoConnector` | `AudioNodeQdevIoConnectorObsolete` |
| `EventThreadPull` (node_editor_ide threading) | `EventThreadPullObsolete` |

### Saved-graph последица (приета)

Стари графи с `"AudioSource"` инстанцират **новия** SampledData нод; QDevIO
edges-ите към AudioDisplay/Mux/Demux отпадат (type mismatch). Стари графи с
`"AudioDisplay"`/`"MuxNode"`/`"DemuxNode"` (QDevIO свят, alias към `_obsolete`
версиите по REQ-SW-PL-023) работят с `AudioSourceObsolete`. Новите графи
свързват `AudioSource` → DAQ Display (SampledData поток).

## AudioOutput — как се избира форматът (REQ-SW-PL-076)

`AudioOutput` (`Sinks/Audio`) отваря **един** дългоживеещ sink за целия живот на
нода. Форматът се договаря с устройството **преди** да се конвертира каквото и да
е, в този ред (`AudioFormatBridge::resolveFormat()`):

1. **Форматът на източника** (честота + канали + sample encoding от
   дескриптора на входа) — `converted=false`, никаква конверсия.
2. **Същата честота и канали, друг encoding**: F32 → S16 → S32 (само тези трите,
   защото `convert()`/`encode()` произвеждат точно тях). Тук няма ресемплинг —
   само прекодиране, `status()` показва `converted`.
3. **`preferredFormat()` на устройството** — единственият път, който сменя
   честотата и значи ресемплинг.

Стъпка 2 съществува, за да не се ресемплира изобщо, когато устройството приема
честотата на източника: sink на честотата на източника няма граници между
блоковете, които да счупи, а ресемплерът е мястото, където се раждаха артефактите
(вж. по-долу). Логът при отваряне казва кой вариант е приет, напр.:

```
AudioPlaybackEngine: sink opened — <device> · 44100 Hz mono (device accepts the source format at 44100 Hz F32)
AudioPlaybackEngine: sink opened — <device> · 44100 Hz stereo (device accepts 44100 Hz S16 at the source rate — re-encoded, no resampling)
AudioPlaybackEngine: sink opened — <device> · 48000 Hz stereo · converted (device rejected 44100 Hz / 1 ch / 32 bit → using preferred 48000 Hz / 2 ch)
```

### Ресемплингът помни състояние (AC9)

Когато все пак се ресемплира (44100 → 48000, ratio 1.0884), `convert()` ползва
`AudioResample::RateConverter` — **собственост на `AudioPlaybackEngine`**, тоест
един за целия sink, не един на блок. Пази по три числа **на канал**:

| Поле | Какво пази |
|---|---|
| `srcPos` | дробната фаза на следващия изходен семпъл (в координати на текущия блок; `(-1, 0)` в началото, защото следващият изход лежи между последния семпъл на предишния блок и първия на текущия) |
| `lastIn` | последният входен семпъл от предишния блок — ляв съсед на интерполацията през границата |
| `accum` | колко изходни семпъла вече са издадени, за да не се закръгля дължината независимо на всеки блок |

Преди това ресемплерът беше **чиста функция на блок**: `srcPos = i / ratio` от 0
за всеки блок и `outCount = llround(size * ratio)` на блок. При микрофон (блокове
~5.7 ms → 172 граници/s) това дава фазов скок на всяка граница = гъгнене/тракане,
а при TTS (едно изречение = един блок, ratio 2.0) е невидимо, защото 2.0 е цяло
число и блоковата решетка съвпада. Сега 300 блока по 256 семпла дават **същите**
семпли като един блок от 76 800 (`demo_nodeditor_audioresample_tests`).

Състоянието се **нулира** при: създаване/унищожаване на sink, изчистване на
опашката (смяна на изходния формат), смяна на `sampleRate`/канали в дескриптора —
иначе фазата би отговаряла на изхвърлено аудио.

### Underrun е видим (AC10)

Push-mode sink-ът съобщава «изчерпах се» по два различни начина: Qt5 — като
`QAudio::UnderrunError`, Qt6 (ffmpeg backend) — като `IdleState` + `NoError`.
И двете се броят (`underruns()`, по преход, не по нотификация) и се показват в
статуса (`playing · <dev> · 48000 Hz mono · 3 underrun(s)`), а логът е throttled
(първият и всеки 100-тен) — иначе dry устройство пише по ред на всеки блок.

## PlutoSDR RX DAQ нод (REQ-SW-PL-040)

SDR source нод: стриймва IQ семпли от OpenSourceSDRLab PlutoSky 7020-SDR
(AD9363, pre-hacked до AD9361 режим 70 MHz–6 GHz) през **libiio** и ги емитира
като `SampledData` с `domain="iq"` — консумируем от `DaqDisplayNode` (waveform на
I/Q каналите + FFT на канал) БЕЗ промени по display-а.

### Архитектура — Engine → Model → Widget

- **`PlutoSdrEngine`** — libiio обвивка: `iio_create_context_from_uri(uri)` →
  `ad9361-phy` (RX LO frequency / sampling frequency / RF bandwidth / gain mode /
  hardwaregain) + `cf-ad9361-lpc` (enable `voltage0`(I) + `voltage1`(Q)) →
  `iio_device_create_buffer(rx, 4096)` → `iio_buffer_refill()` в worker thread.
  Спиране: атомарен stop флаг + `iio_buffer_cancel()` (libiio ≥ 0.24) + thread
  join — без deadlock при затваряне на графа по време на стрийминг.
- **`PlutoSdrModel`** — тънък контролер: 1 изходен порт `{"sample","Sample"}`,
  connection-count гейт (моделът на VideoFileSourceNode) — стриймва само докато
  потребителят е натиснал Start И има поне една връзка; последната връзка
  махната → auto-stop. Всеки refill-нат буфер се обвива в `shared_ptr<SampledData>`
  с дескриптор: `sampleRate` = конфигурираният (Hz), `channels` = `[{"I",INT16},
  {"Q",INT16}]`, `endianness` = LittleEndian, `unit` = "raw", `domain` = "iq",
  `deviceId` = "plutosdr", `sourceName` = "PlutoSky 7020-SDR".
- **`PlutoSdrWidget`** — URI (default `ip:192.168.2.1`), честота (MHz, 70–6000),
  sample rate (MSPS, 0.2–7.5), gain mode (manual/fast_attack/slow_attack) + gain,
  Start/Stop, статус label (connected/streaming/error).

### URI — USB или Ethernet

Същата URI работи и за USB gadget-а, и за Ethernet-а: `ip:192.168.2.1`
(Ethernet, default) или `usb:` (USB auto-detect). USB throughput-ът е
**~5–7.5 MSPS** (не 61.44 MSPS) — практическият лимит за USB gadget-а; UI
ограничава sample rate до 7.5 MSPS.

### libiio зависимост (опционална)

`find_package(PkgConfig QUIET)` + `pkg_check_modules(IIO QUIET libiio)` с
`find_package(libiio QUIET)` fallback (моделът на OpenCV). Без libiio plugin-ът
се build-ва нормално без нода; с libiio се дефинира `HAVE_LIBIIO` и нодът се
компилира + регистрира под `"Sources/SDR"`.

### Как се ползва

1. Добави `PlutoSDR RX` от палитрата (`Sources/SDR`).
2. Свържи изхода към `DAQ Display` (`Displays/DAQ`).
3. Настрой URI/честота/sample rate/gain и натисни **Start**.
4. В DAQ Display добави plot карта: канал 0 (I) или 1 (Q), Time Domain или FFT.

## System Monitor source нод (REQ-SW-PL-041)

**Linux-only** source нод: чете системна телеметрия от `/proc` и `/sys`
(CPU usage, RAM, температура, мрежа) на QTimer и я емитира като `SampledData` с
`domain="system"` — консумируем от `DaqDisplayNode` (waveform на CPU/RAM/temp
каналите) БЕЗ промени по display-а.

### Архитектура — Engine → Model → Widget

- **`SystemMonitorEngine`** — чете `/proc/stat` (CPU delta: user+nice+system+idle+
  iowait+irq+softirq+steal), `/proc/meminfo` (RAM%: `(MemTotal-MemAvailable)/
  MemTotal*100`), `/sys/class/hwmon/*/temp*_input` (първият намерен сензор,
  милиградуси → °C) и `/proc/net/dev` (RX/TX bytes delta → kbps, без loopback).
  Timer-based (QTimer), не worker thread — четенето на /proc е <1 ms.
- **`SystemMonitorModel`** — тънък контролер: 1 изходен порт `{"sample","Sample"}`,
  connection-count гейт (моделът на PlutoSdrModel) — polling-ва само докато
  потребителят е натиснал Start И има поне една връзка; последната връзка
  махната → auto-stop. Всяка poll стойност се обвива в `shared_ptr<SampledData>`
  с дескриптор: `sampleRate` = 1/interval (Hz), `channels` =
  `[{"cpu_percent",FLOAT32}, {"ram_percent",FLOAT32}, {"cpu_temp_c",FLOAT32},
  {"net_rx_kbps",FLOAT32}, {"net_tx_kbps",FLOAT32}]`, `endianness` = LittleEndian,
  `unit` = "percent", `domain` = "system", `deviceId` = "sysmon",
  `sourceName` = "Linux System Monitor".
- **`SystemMonitorWidget`** — polling interval (0.1–5.0 s, default 1.0 s), чекбокси
  за метрики (CPU/RAM/Temp/Network), Start/Stop, статус label (текущи стойности
  или "Idle").

### Платформена поддръжка

Първа версия — **Linux-only** (четене от `/proc` и `/sys`). Връзката се охранява
чрез `HAVE_SYSTEM_MONITOR` (CMake: `if(NOT WIN32)`) — на Windows build-ът минава
без нода. Windows поддръжка (PDH/WMI) е бъдещо изискване.

### Как се ползва

1. Добави `System Monitor` от палитрата (`Sources/System`).
2. Свържи изхода към `DAQ Display` (`Displays/DAQ`).
3. Настрой polling interval и метриките, натисни **Start**.
4. В DAQ Display добави plot карта: канал 0 (CPU%), 1 (RAM%), 2 (temp °C),
   3 (RX kbps) или 4 (TX kbps), Time Domain.

## Gamepad source нод (REQ-SW-PL-042)

**Linux-only** source нод: чете оси и бутони от USB gamepad през Linux joystick
API (`/dev/input/js0`, non-blocking `read()` на `struct js_event`) на QTimer
poll (default 60 Hz) и ги емитира като `SampledData` с `domain="gamepad"` —
консумируем от `DaqDisplayNode` (waveform на осите/бутоните) БЕЗ промени по
display-а. Тестван с ShanWan USB gamepad (VID:081f, PID:e001).

### Архитектура — Engine → Model → Widget

- **`GamepadEngine`** — Linux joystick API wrapper: `open("/dev/input/js0",
  O_RDONLY|O_NONBLOCK)`, `ioctl(JSIOCGAXES/JSIOCGBUTTONS)` за capability query,
  QTimer polling (30–120 Hz, default 60). Всяка poll дренира pending
  `js_event`-ите: осите се нормализират от `int16 [-32767, 32767]` до
  `float [-1.0, 1.0]`, бутоните са `0.0` (натиснат) / `1.0` (отпуснат) по
  Linux joystick конвенцията. След дренажа емитира `stateReady(state)`.
- **`GamepadModel`** — тънък контролер: 1 изходен порт `{"sample","Sample"}`,
  connection-count гейт (моделът на SystemMonitorModel) — polling-ва само
  докато потребителят е натиснал Start И има поне една връзка; последната
  връзка махната → auto-stop. Всяко състояние се обвива в
  `shared_ptr<SampledData>` с дескриптор: `sampleRate` = poll rate (Hz),
  `channels` = `[{"axis_x",FLOAT32}, {"axis_y",FLOAT32}, {"axis_z",FLOAT32},
  {"axis_rz",FLOAT32}, {"button_a",FLOAT32}, {"button_b",FLOAT32},
  {"button_x",FLOAT32}, {"button_y",FLOAT32}, {"button_lb",FLOAT32},
  {"button_rb",FLOAT32}, {"button_back",FLOAT32}, {"button_start",FLOAT32}]`,
  `endianness` = LittleEndian, `unit` = "normalized", `domain` = "gamepad",
  `deviceId` = "gamepad", `sourceName` = "USB Gamepad".
- **`GamepadWidget`** — device path (default `/dev/input/js0`), poll rate
  (30–120 Hz, default 60), 4 axis value label-а (X/Y/Z/Rz), 8 button state
  индикатора (green = натиснат, gray = отпуснат), Start/Stop, статус label.

### Платформена поддръжка

Първа версия — **Linux-only** (Linux joystick API). Връзката се охранява чрез
`HAVE_GAMEPAD` (CMake: `if(NOT WIN32)`) — на Windows build-ът минава без нода.
Windows поддръжка (XInput/DirectInput) е бъдещо изискване.

### Как се ползва

1. Свържи USB gamepad-а (появява се като `/dev/input/js0`).
2. Добави `Gamepad Input` от палитрата (`Sources/Gamepad`).
3. Свържи изхода към `DAQ Display` (`Displays/DAQ`).
4. Настрой device path/poll rate (по желание), натисни **Start**.
5. В DAQ Display добави plot карта: канал 0–3 (оси X/Y/Z/Rz) или 4–11
   (бутони A/B/X/Y/LB/RB/Back/Start), Time Domain.

## File Record + File Playback DAQ нодове (REQ-SW-PL-043)

Двойка нодове за запис и възпроизвеждане на `SampledData` потоци на диск:

- **File Record** (Sink, `"Sinks/File"`) — консумира `SampledData` от графа и го
  записва на диск като raw bytes + JSON sidecar (метаданни);
- **File Playback** (Source, `"Sources/File"`) — чете записания файл + sidecar,
  реконструира `SampledStreamDescriptor` и емитира `SampledData` на записания
  sample rate.

### Файлов формат

Два файла с еднаква база:

- `*.sdf` — raw interleaved sample bytes (точно както идват от източника);
- `*.sdf.json` — JSON sidecar с `SampledStreamDescriptor`:
  `{"sampleRate": 2400000, "channels": [{"name":"I","type":"INT16"},
  {"name":"Q","type":"INT16"}], "domain": "iq", "deviceId": "plutosdr",
  "sourceName": "PlutoSky 7020-SDR", "endianness": "LittleEndian"}`.

Форматът е прост и debuggable: raw bytes + JSON метаданни. Няма custom binary
header — sidecar-ът е човешки четим.

### Архитектура — Model → Widget

- **`FileRecordModel`** — тънък контролер (Sink): 1 входен порт
  `{"sample","Sample"}`; при всяко пристигане на данни записва raw bytes във
  файла; при Start записва sidecar JSON (дескрипторът се взема от първия
  chunk); при Stop flush + close. `save()`/`load()` персистират файловия път.
- **`FileRecordWidget`** — файлов път (Browse), Start/Stop запис, статус label
  (bytes written).
- **`FilePlaybackModel`** — тънък контролер (Source): 1 изходен порт
  `{"sample","Sample"}`; чете `*.sdf` + `*.sdf.json`, реконструира
  дескриптора, емитира данните на записания sample rate (QTimer-базирано
  темпо, chunk 4096 семпла). Connection-count гейт (моделът на
  SystemMonitorModel) — таймерът върви само докато потребителят е натиснал
  Play И има поне една връзка; последната връзка махната → auto-stop.
  `save()`/`load()` персистират файловия път.
- **`FilePlaybackWidget`** — файлов път (Browse), Play/Stop, статус label
  (position/duration, напр. "1.2s / 10.0s").

### Темпо на Playback

QTimer с интервал = chunkSize / sampleRate. Всеки тик емитира един chunk
(напр. 4096 семпла). Ако sampleRate е 2.4 MSPS и chunk е 4096 → интервал
~1.7ms. За ниски sample rates (System Monitor 1 Hz) chunk-ът е 1 семпъл →
интервал 1s. При sub-ms интервали (високи sample rates) интервалът се
clamp-ва до 1 ms — темпото е приблизително, но данните се емитират в ред.

### Платформена поддръжка

Файловият I/O е **cross-platform** — нодовете се компилират навсякъде (без
platform guard, за разлика от Linux-only System Monitor/Gamepad).

### Как се ползва

1. Добави `File Record` от палитрата (`Sinks/File`) и `File Playback`
   (`Sources/File`).
2. Свържи източник (напр. `PlutoSDR RX` или `System Monitor`) → `File Record`.
3. Задай файлов път (напр. `/tmp/iq.sdf`) и натисни **Start** — записва се
   `iq.sdf` + `iq.sdf.json`; натисни **Stop** за финализиране.
4. Добави `File Playback`, задай същия път, свържи изхода към `DAQ Display`
   (`Displays/DAQ`) и натисни **Play** — данните се възпроизвеждат на записания
   sample rate.
5. В DAQ Display добави plot карта: канал 0 (I) или 1 (Q), Time Domain.

## Network Source + Network Sink DAQ нодове (REQ-SW-PL-044)

Двойка нодове за предаване на `SampledData` потоци по мрежа:

- **Network Source** (Source, `"Sources/Network"`) — слуша на порт (UDP/TCP),
  приема frames, реконструира `SampledData` с UI-конфигурирания дескриптор и
  го емитира в графа;
- **Network Sink** (Sink, `"Sinks/Network"`) — консумира `SampledData` от графа,
  сериализира го и го изпраща по UDP/TCP.

### Wire формат (MSSD framing)

Length-prefixed framing, базиран на Qt (всички цели числа little-endian):

```
[4-byte magic "MSSD"][4-byte sampleCount][4-byte bytesPerSample][raw sample bytes]
```

- **UDP:** всеки datagram носи точно един frame.
- **TCP:** същият framing като byte stream — приемникът обработва partial
  frames (frame може да премине през няколко read-а / няколко frames в един
  read). Дължината на frame-а се извлича от header-а:
  `12 + sampleCount × bytesPerSample`.
- Дескрипторът (sampleRate, channels) **не** се носи на wire-а — конфигурира
  се в UI-то на двете страни (v1, без out-of-band exchange). Wire-ът носи само
  raw sample bytes.

### Архитектура — Model → Widget

- **`NetworkSourceModel`** — тънък контролер (Source): 1 изходен порт
  `{"sample","Sample"}`; `QUdpSocket` (UDP) / `QTcpServer` + `QTcpSocket`
  (TCP) слуша на порт; при пристигане на frame реконструира `SampledData` с
  UI-конфигурирания дескриптор (sampleRate, channels, тип INT16/FLOAT32) и
  емитира `dataUpdated(0)`. Connection-count гейт (моделът на
  SystemMonitorModel) — listener-ът върви само докато потребителят е натиснал
  Start И има поне една връзка; последната връзка махната → auto-stop.
  `save()`/`load()` персистират protocol/port/sampleRate/channels.
- **`NetworkSourceWidget`** — протокол (UDP/TCP), порт, sampleRate (Hz),
  channels (брой + тип), Start/Stop, статус label (bytes received).
- **`NetworkSinkModel`** — тънък контролер (Sink): 1 входен порт
  `{"sample","Sample"}`; при всяко пристигане на данни сериализира raw bytes
  в MSSD frame и изпраща — `QUdpSocket::writeDatagram` (UDP) /
  `QTcpSocket::write` (TCP, асинхронен connect). `save()`/`load()` персистират
  protocol/host/port.
- **`NetworkSinkWidget`** — протокол (UDP/TCP), адрес + порт, Start/Stop,
  статус label (bytes sent).

### Платформена поддръжка

Qt Network модулът е част от Qt5/Qt6 — нодовете са **cross-platform** (без
platform guard, без външни зависимости).

### Как се ползва

1. Добави `Network Source` от палитрата (`Sources/Network`) и `Network Sink`
   (`Sinks/Network`).
2. Настрой Source-а: протокол (UDP/TCP), порт (напр. 5000), sampleRate,
   channels (брой + тип) — и натисни **Start**.
3. Настрой Sink-а: същия протокол, адрес (напр. `127.0.0.1`) + порт — и
   натисни **Start**.
4. Свържи източник (напр. `PlutoSDR RX` или `System Monitor`) → `Network Sink`
   и `Network Source` → `DAQ Display` (`Displays/DAQ`).
5. Дескрипторът на Source-а трябва да съвпада с дескриптора на изпращача
   (sampleRate, channels, тип) — wire-ът носи само raw bytes.

## `${VAR}` в сцените (REQ-SW-PL-091)

`.flow` в git **никога** не носи абсолютен път и не изисква експортирани
променливи: носи `${DAQSTER_DEPS}/clip.mp4` (или `ref` към каталога), а
**нодът, който консумира пътя**, го разширява при `load()`. Затова една и съща
сцена работи в IDE-то, в `NodeRunner` и в `HeadlessEngine` на чиста машина — без
временни копия на сцената и без env.

Механизмът е `Daqster::SceneVariables` (`src/plugins/common/Scene/`) — една
таблица на машина:

| Ниво (първото печели) | Откъде идва |
|---|---|
| 1. override | подаден от викащия: `expandDetailed(raw, overrides)` |
| 2. конфиг на машината | група `paths` във `<config>/Daqster/scene-variables.json` |
| 3. среда | `qgetenv(NAME)` |
| 4. — | празно: токенът остава видим и се докладва |

Синтаксис: `${X}`, `${X:-default}`, `${X:?съобщение}` (връща празно и докладва
токена + съобщението — нодът го превръща в `NodeValidationState::Error`, който
именува липсващото) и `$$` за литерален `$`. Непознат `${X}` без default
**остава буквално**, за да се види кой път е счупен. Празна стойност на всяко
ниво не е стойност — `${DEPS}/x` с празна `DEPS` не бива да става `/x`.

Файлът: `DAQSTER_SCENE_VARIABLES` (env, за тестове) → иначе първият кандидат, в
който вече има файл → иначе launcher-независимият
`~/.config/Daqster/scene-variables.json` (децата на IDE-то получават
`XDG_CONFIG_HOME=~/.config/daqster`, тоест `GenericConfigLocation` сам не стига).
Писане: `setPathToken()`/`removePathToken()`/`pathTokens()`;
`seedFromEnvironment()` копира познатите имена от средата **само ако ключът
липсва** (конфигурирана машина не се връща към каквото е експортирал launcher-ът).

Правилото: **`.flow` в git носи `${VAR}` или `ref`, никога абсолютен път; нодът
разширява при зареждане.** `*Ref`/`namedRef` ключовете НЕ се разширяват — те са
идентификатори за каталога, не пътища. Днес това правят `VideoFileSource` и
`FilePlayback`.

Пазачът на правилото е `scripts/check-scene-paths.sh` (ctest: `scene_paths`):
обхожда `git ls-files '*.flow'` и изисква всяко поле-път (`*Path`/`*File`/
`*Binary`) да е празно, относително име до сцената или
`${DAQSTER_VIDEO_FILE:-<име>}`; абсолютен път (`/mnt/...`), `${DAQSTER_DEPS}`,
`${HOME}` или абсолютна стойност по подразбиране е провал. Без baseline — дългът
е нула. Сцени извън repo-то не се съдят (`--dir <dir>` ги проверява само по
изрично искане).

**Относителните пътища в сцената се решават спрямо директорията на сцената**
(същата REQ, втората половина). Токенът не е единственият преносим вид: сцена
може да носи файл, който лежи до нея — `"filePath": "bars_h265_1080p25_x3.mp4"`,
без токен и без абсолютен път. `expand()` сам не може да изрази това, защото
относителен път, подаден на платформата, се решава спрямо **cwd на процеса** —
вярно само ако процесът е стартиран в директорията на сцената. Затова:

- хостът, който чете `.flow`-а (`HeadlessEngine`, `RuntimeShell`,
  `NodeEditorIdeObject`), извиква `SceneVariables::adoptSceneFile(<път до
  .flow>)` **преди** JSON-ът да стигне до графовия модел;
- нодът вика `resolvePath()`, не `expand()`: токените се разширяват както досега,
  после относителният резултат се закача за `sceneDirectory()` и се нормализира
  лексикално (`..` се сгъва; файловата система не се пита — файлът може още да
  не съществува, а сцената може да е зад symlink), а абсолютният остава непокътнат;
- без токен и без сцена → **празно + причина**, никога cwd; `NodeValidationState`
  имени трите различни дефекта: неразрешен `${X}`, относителен път без сцена,
  липсващ файл.

Недомантиран резултат тук няма: `setSceneDirectory("")` изчиства, а
`adoptSceneFile("")` (сцена от REST/`reloadFlow`, не от файл) **оставя**
текущата директория — hot-reload не бива да обръща собствените си относителни
пътища на cwd-относителни.

## Зависимости

Plugin-ът изисква следните Qt модули и библиотеки:
- **Qt::Core, Qt::Gui** — основни Qt модули
- **Qt::Charts** — за графична визуализация
- **Qt::Multimedia** — за аудио и видео функционалност (AudioSource, Video нодове)
- **Qt::Network** — за мрежова комуникация (StreamSource, NetworkSource/Sink)
- **Qt::OpenGL** — за rendering
- **QtNodes** — node editor library
- **NodeEditorLibrary** — споделена библиотека за node editor
- **frame_work** — Daqster core framework
- **OpenCV 4.x (ОПЦИОНАЛЕН)** — само за OpenCV video ефектите (GaussianBlur, Canny, Threshold)
- **NVML (ОПЦИОНАЛЕН)** — само за GPU Monitor нода (REQ-SW-PL-045)
- **Linux-only (платформен guard)** — Jack Detect нода (REQ-SW-PL-046) се компилира само на non-Windows (`if(NOT WIN32)` → `HAVE_JACK_DETECT`); няма външна библиотека — чете `/proc/asound`

### OpenCV (опционален)

`find_package(OpenCV QUIET)` в `CMakeLists.txt` + `option(DAQSTER_USE_OPENCV ... ON)`. Когато `DAQSTER_USE_OPENCV=ON` и OpenCV е открит:
- `OpenCVTransforms.cpp` се компилира и дефинира `HAVE_OPENCV`
- OpenCV ефектите (GaussianBlur, Canny, Threshold) се добавят към комбо-то на `VideoEffectNode` (CpuOnly)
- `${OpenCV_INCLUDE_DIRS}` / `${OpenCV_LIBS}` се подават към `create_plugin()`

Когато OpenCV липсва или `DAQSTER_USE_OPENCV=OFF`, plugin-ът се build-ва нормално с базовите QImage ефекти; OpenCV ефектите отсъстват от комбо-то. Проверено: Qt5 (5.15.2) + Qt6 (6.9.2) builds PASS и с двата варианта (OpenCV 4.6.0 / без OpenCV).

### NVML (опционален — GPU Monitor, REQ-SW-PL-045)

`find_library(NVML_LIBRARY nvidia-ml)` + `find_path(NVML_INCLUDE_DIR nvml.h)` в `CMakeLists.txt`. Когато и двете са открити:
- `Sources/GpuMonitor/` (`GpuMonitorEngine`, `GpuMonitorModel`, `GpuMonitorWidget`) се компилира и дефинира `HAVE_NVML`
- `GpuMonitorModel` се регистрира като `"Sources/GPU"` в `registerNodes()`
- `${NVML_INCLUDE_DIR}` / `${NVML_LIBRARY}` се подават към `create_plugin()`

Когато NVML липсва, plugin-ът се build-ва нормално без GPU Monitor нода (същият опционален модел като OpenCV). Проверено: Qt5 (5.15.2) + Qt6 (6.9.2) builds PASS с NVML (RTX 3070 Laptop GPU); hardware smoke — метриките (util/mem/temp/power/fan/clock) се четат коректно през NVML API.

### Jack Detect (Linux-only платформен guard — REQ-SW-PL-046)

`if(NOT WIN32)` в `CMakeLists.txt`:
- `Sources/JackDetect/` (`JackDetectEngine`, `JackDetectModel`, `JackDetectWidget`) се компилира и дефинира `HAVE_JACK_DETECT`
- `JackDetectModel` се регистрира като `"Sources/Audio"` в `registerNodes()`
- На Windows plugin-ът се build-ва нормално без Jack Detect нода (няма външна зависимост — чете се `/proc/asound`)

`JackDetectEngine` poll-ва `/proc/asound/card*/codec#*/jack*` (QTimer, default 500ms), парсва редове `Pin 0x21 (Headphone): present = No` и емитира `jacksChanged()` само при промяна (event-driven). `JackDetectModel` обвива jack-овете в `SampledData` с `SampledStreamDescriptor` (domain="jack", deviceId="hda", sourceName="HDA Jack Detect", динамични FLOAT32 канали — по един на jack, стойности 0.0/1.0). Когато jack файлове липсват (ядрото не ги експонира), нодът репортва празен статус без crash. Проверено: Qt5 (5.15.2) + Qt6 (6.9.2) builds PASS; headless smoke PASS (offscreen, без jack файлове — празен статус, без crash).

## Qt5/Qt6 съвместимост (VideoCompat.h)

Video нодовете използват Qt Multimedia API, който се различава между Qt5 и Qt6. Разликите са абстрахирани в `Sources/Video/VideoCompat.h` (по модела на съществуващия `AudioCompat.h`) — namespace от type aliases и inline helpers с version-agnostic API за caller-ите:

- **Frame capture:** Qt6 `QVideoSink` (`videoFrameChanged`) vs Qt5 `QVideoProbe` (`videoFrameProbed`) — и двете доставят `QVideoFrame`. Qt6 транспортира кадъра zero-copy; Qt5 прави OWNED копие (`frameToOwnedFrame`, NV12/YUV420P) за безопасно преминаване през графа.
- **Frame transport:** `VideoCompat::frameToFrame()` — Qt6 identity (ref-count bump), Qt5 `frameToOwnedFrame()` (map + memcpy plane-ове в `QAbstractPlanarVideoBuffer`). `pixelFormatInt()` нормализира Qt5/Qt6 pixel format за `[PERF]` маркерите.
- **Camera enumeration:** Qt6 `QMediaDevices::videoInputs()` vs Qt5 `QCameraInfo::availableCameras()`
- **Media source:** Qt6 `QMediaPlayer::setSource(QUrl)` vs Qt5 `setMedia(QMediaContent)`
- **Playback state / error сигнали:** Qt6 `playbackStateChanged(PlaybackState)` / `errorOccurred(Error, QString)` vs Qt5 `stateChanged(State)` / `error(Error)` — транспортират се като int/callback (и двата enum-а споделят едни и същи unscoped стойности)
- Qt6 camera routing изисква `QMediaCaptureSession` (създаден като child на sink-а, за да съвпада lifetime-ът с frame capture-а)

## Вид на плъгина

Това е **HEADLESS** плъгин — няма GUI. `Initialize()` връща `true` без да създава прозорец.
Целта му е единствено да регистрирува нодове в nodeeditor registry-я.

Такива плъгини се откриват от `node_editor_ide` чрез:
```cpp
QObjectList providers = pm->instances(INodeProvider_IID);
```

## Windows — специфики

Видео пайплайнът в Daqster зависи от Qt Multimedia backend-а, който се различава
между Qt5 и Qt6. По-долу са описани специфичностите за Windows.

### Qt6 (препоръчително)

- **FFmpeg backend** — работи из-кутия (bundled). RTSP стриимове се възпроизвеждат
  нативно без допълнителни инсталации. H.264 и H.265 декодерите са вградени в
  Qt6 FFmpeg build-а.
- **Хардуерно декодиране** — поддържа се през D3D11VA и DXVA2. За да включите
  HW декодиране, задайте:
  ```
  QT_FFMPEG_DECODING_HW_DEVICE_TYPES=d3d11va
  ```
  (или `dxva2` вместо `d3d11va`).
- **Zero-copy display** — `VideoFrameData` и GPU display пътят (HW буфер → RHI
  текстура → екран) са **Qt6-only** и на Windows. При активен HW decode няма
  CPU копия на кадрите.

### Qt5 (ограничена поддръжка)

- **WMF backend** — Qt5 по подразбиране използва Windows Media Foundation (WMF).
  RTSP поддръжката е ограничена или липсва в стандартния Qt5 build.
- **RTSP на Windows** — за RTSP стриимове на Qt5 се нуждае от **GStreamer-build**
  на Qt Multimedia + **GStreamer runtime** (plugins-good, plugins-bad, libav) +
  изложена променлива `GST_PLUGIN_PATH`, указваща към директорията с плъгините.
  Това изисква отделна инсталация и конфигурация.
- **Zero-copy display** — Qt5 (2026-08-13, NV12-direct) вече транспортира
  OWNED копия на декодираните кадри (`VideoCompat::frameToOwnedFrame`), така че
  `VideoFrameData` се използва и на Qt5. GPU display (detached GL blit прозорец,
  `DAQSTER_GL_BLIT=1`) работи на Qt5 с NV12/YUV420P шейдърен път; RGB формати
  падат на QImage. За максимална производителност пак се препоръчва Qt6.

### Препоръка

**Използвайте Qt6 на Windows** — осигурява нативна RTSP поддръжка, bundled
видео кодеци и zero-copy GPU display без допълнителни зависимости.

## Как да добавиш нов INodeProvider плъгин

1. Създай клас наследяващ `QBasePluginObject` + `INodeProvider`
2. Имплементирай `registerNodes()` — registriрай моделите
3. В QPluginInterface конструктора задай `PLUGIN_TYPE_NAME` (за GUI групиране)
4. В CMakeLists.txt използвай `create_plugin()` с `REQUIRES_LIBRARIES` → `QtNodes`, `frame_work`

## Свързана документация

- [IPluginInterface](../../Architecture/framework/README.md) — как плъгините се откриват
- [INodeProvider](../../Architecture/plugins/README.md) — capability discovery mechanism
- [Node Editor IDE](../node_editor_ide/README.md) — потребителят на този плъгин
  - [REQ-SW-PL-018](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-018-video-source-and-processing-nodes.md) — Video Source & Processing Nodes (5-те video node модела + VideoCompat.h)
  - [REQ-SW-PL-019](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-019-video-transform-node-configurable-operations.md) — Video Transform Node (премахнат 2026-08-26, операциите покрити от VideoEffectNode)
  - [REQ-SW-PL-020](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-020-zero-copy-video-frame-display.md) — Zero-Copy Video Frame Transport & GPU Display (VideoFrameData, source/output nodes, Qt6 GPU display)
  - [REQ-SW-PL-024](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-024-audio-source-sampleddata-migration.md) — AudioSource (Mic) миграция от QDevIO към SampledData
  - [REQ-SW-PL-028](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-028-video-effect-node.md) — VideoEffectNode (GPU/CPU backend по ефект, включва blur/OpenCV)
  - [REQ-SW-PL-029](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-029-custom-shader-node.md) — CustomShaderNode (runtime GLSL, GPU-only)
  - [REQ-SW-PL-030](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-030-frame-sampler-node.md) — FrameSampler (ресемплиране)
  - [REQ-SW-PL-032](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-032-video-frame-consolidation.md) — Video Frame Consolidation (един VideoFrameData тип, Фаза 3)
  - [REQ-SW-PL-034](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-034-video-output-node-embedded-effects.md) — VideoOutputNode embedded effects (опционални, default none)
  - [REQ-SW-PL-043](../../../DevelopmentProcess/requirements/active/plugins/REQ-SW-PL-043-file-record-playback-nodes.md) — File Record + File Playback DAQ nodes (raw bytes + JSON sidecar)

## _obsolete rename strategy_

До **[REQ-SW-PL-020]**, `QDevIO` приложението `DisplayWorld` беше преименувано на `_obsolete` (rename-стратегия) за съществена архитектурна промяна. `DaqDisplayNode` остава единственият нод с реален UI в `Displays/`, като наследник от `DisplayWorld`. Към **`1ffac96`** `QDevIO` е преименувано. При **`4ba278b`** `DaqDisplayNode` е наследник от `DisplayWorld`.

## off-GUI threading model

`DaqDisplayNode` не се стартира в GUI потребителското съземе. Комуникацията с основния интерфейс е изградена със `QThreadPool` + `Qt::QueuedConnection`, което гарантира, че FFT/канализация на графиките винаги се изпълнява в работна работа, а не в основния UI потребителски контекст. `QDataStream` изходният канал е намерен за сериализация (пре-поредица на `QVariant`). `QThread` е дефолтна възможност за асинхронизация — `DaqDisplayNode` по-специализира работата за `QDataStream` и `QPlotWidget`-ът.

### QDevIO → SampledData migration (_obsolete strategy)
Since REQ-SW-PL-023/PL-024, all legacy QDevIO components are renamed with an `_obsolete` suffix
(class `XxxObsolete`, files `XxxObsolete.{h,cpp,ui}`, registered name `XxxObsolete`, caption "(obsolete)")
but keep their original working implementation. Alias subclasses keep the old registered names where
the key is not taken by a new node. The new `DaqDisplayNode` (SampledData) and the new
`AudioSourceDataModel` (SampledData) take the current names. Both worlds coexist so capabilities and
speed can be benchmarked head-to-head; the _obsolete components are deleted at the very end.

**Display consolidation:** the SampledData display world is consolidated onto `DaqDisplayNode` as the
single canonical implementation. `GenericDisplayNode` (legacy key "GenericDisplay") and
`AudioDisplayAlias` (legacy key "AudioDisplay") are thin subclasses that override only name()/caption()
and inherit the full multi-plot/FFT/ring-buffer behavior. The "AudioDisplay" key therefore resolves to
the real SampledData display — NOT the QDevIO obsolete node. The QDevIO world stays alive under
"AudioDisplayObsolete" / "QDevIoDisplayObsolete" for old QDevIO graphs. No data work happens on the
GUI thread: capture runs in a QThread worker, decode/FFT/point-build in the shared ComputePool
(REQ-SW-PL-039), and the GUI thread only does `series->replace()` + `axis->setRange()` via a queued
result bridge.

### DAQ Display v2 (REQ-SW-PL-025)
- **Physical decode** — `SampledData::decodeToPhysical()` (header-only): `raw × amplitudeScale + amplitudeOffset`
  without normalization/centering/clamp (raw ints passthrough the scale, FLOAT32/64 passthrough value).
  `decodeToNormalizedF32` stays unchanged for the normalized per-card mode.
- **Unit axes** — per-card `QValueAxis` titles from `SampledStreamDescriptor`: Time Domain → X "Time (s)",
  Y = `descriptor.unit` (fallback "normalized"/"amplitude"); Frequency → X "Frequency (Hz)", Y = unit
  (or "Magnitude" in normalized mode). Physical Y-ranges are data-driven (min/max ± ~5% padding;
  spectrum [0, maxMag × 1.05]); normalized cards keep [-1, 1].
- **Worker-owned ring buffer** — N-second rolling per-channel raw history (default 10 s, `ringSeconds`);
  appended on each compute pass, reset on descriptor change (sampleRate/channels/bytesPerFrame);
  FFT from the ring tail (≤4096), Time Domain shows the whole window (≤2000 points). All ring access
  happens on the worker thread — no data mutex, same immutable-copy model as v1.
- **save()/restore()** — new optional fields `ringSeconds` (node) + `mode`/`unitAxes` (per card) with
  defaults (10.0 / "normalized" / true); old v1 files load unchanged (backward compatible).
