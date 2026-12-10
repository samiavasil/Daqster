# Plugins

Родител: [Architecture Overview](../README.md) | [Documentation Index](../../index.md)

Съседни подсистеми: [Applications](../apps/README.md) | [Framework](../framework/README.md)

Плъгините добавят функционалности към Daqster приложението. Зареждат се динамично и комуникират чрез дефинирани интерфейси.

## Available Plugins

| Plugin | Локация | Тип | Описание |
|--------|---------|-----|----------|
| **Node Editor IDE** | `src/plugins/node_editor/node_editor_ide/` | APPLICATION_PLUGIN | IDE shell — `QMainWindow` + `NodeEditorWidget` (QtNodes canvas), открива `INodeProvider`-и; + `NodeSupport` (`libNodeEditorLibrary.so`) |
| **Nodeditor Nodes** | `src/plugins/node_editor/nodeditor_nodes/{core,gui}/` | Node Provider (`core`) + Widget Provider (`gui`) | Доставя Audio/Video/DAQ/Display/Routing нодове; `core` е headless, `gui` държи widget-ите |
| **Runtime Host Headless** | `src/plugins/runtime_host/headless/` | Runtime Host | `IRuntimeHost` — вдига граф без GUI (`HeadlessEngine`) |
| **Runtime Host GUI** | `src/plugins/runtime_host/gui/` | Runtime Host | `IRuntimeHost` — вдига графа с прозорци (`RuntimeShell` + MDI) |
| **QtCoinTrader** | `src/plugins/qt_coin_trader/` | APPLICATION_PLUGIN | Cryptocurrency trading plugin (QML UI) |
| **Requirements Manager** | `src/plugins/requirements_manager/` | APPLICATION_PLUGIN | Markdown-based traceable requirements viewer/editor (RDD) |

> Всеки плъгин може да има **`core`** (headless, widget-free) и **`gui`** (QtWidgets)
> половина — виж [core-gui-split](../core-gui-split.md). Договорите:
> [capabilities](../capabilities.md).

### Plugin документация

Всяка основна плъгин компонента има своя документация:

- [Node Editor IDE](../../plugins/node_editor_ide/README.md) — архитектура, NodeSupport, INodeProvider discovery
- [Nodeditor Nodes](../../plugins/nodeditor_nodes/README.md) — INodeProvider/IWidgetProvider доставчик, доставени нодове
- [Node Editor (подсистема)](../node_editor/README.md) — цялостният изглед + [nodes.md](../node_editor/nodes.md)

### Requirements Manager (REQ-SW-PL-009 — Interactive Dependency Graph Viewer)

Плъгинът `requirements_manager` (`src/plugins/requirements_manager/`) е Markdown-based
requirements viewer/editor. Изгледите са организирани в `QTabWidget`:

- **Порта към DONE (REQ-SW-PL-107):** „Mark Done & Archive“ отказва с **едно**
  съобщение, което изрежда всичко липсващо (неотметнат AC, липсващ/неприемащ ревю
  запис, код извън `develop` — с клона, на който е), а `IMPLEMENTED` изискване с
  четирите условия носи `✓` в дървото и се брои в „кандидати за DONE: N“;
  решението е едно (`DoneGate`), изчислено при зареждане, не записано във файла.
  Двете половини се пълнят различно: файловата (AC + ревю запис) — веднага, а
  `develop` — асинхронно (`DoneGateCheck`: `git` child през `ProcessOwner`,
  `cat-file --batch-check` по едно на репо), защото чакане в плъгин е забранено от
  `check_no_event_loops.cmake`; дотогава полето е „още тече“ и отказва, а редовете
  се обновяват на място, без reset на дървото.

- **Едно определение за DONE (REQ-SW-PL-110):** условията са AC (само критериите
  от секцията „Как ще разберем, че работи“), завършени зависимости (`DONE` или
  `IMPLEMENTED` след `RequirementsValidator::normalizedStatus`, липсваща блокира
  с ID), приемащ ревю запис, код в `develop` и зона `archive/` когато статусът е
  `DONE`. Всичките живеят в `DoneGate`, така че действието, значката и броячът не
  могат да се разминат; `scripts/check-req-done.sh` проверява подмножество (зона,
  ревю, код) и го казва в изхода си.

- **Пропуснати файлове (REQ-SW-PL-110):** `RequirementsParser::parseDirectory()`/
  `parseDirectories()` приемат незадължителен `QVector<SkippedFile>*`
  (`{path, section, reason}`); кандидат-файл (`REQ-*.md`, `DRAFT-REQ-*.md` или H1 с
  `REQ-`), който не се чете като изискване, се събира с причина на човешки език —
  дословно същата, която печата `validate-traceability.sh`. `RequirementsWidget`
  показва `Файлове: X · пропуснати: K` (`rootStatusLabel`), tooltip с всеки файл и
  `Issue` без ID в отчета, вместо да губи файла.

- **Requirements** — дърво + детайли (предишен Phase 1&2 UI).
- **Dependency Graph** — интерактивна визуализация на зависимостите:

  - `DependencyGraphData` (QtCore-only) — граф + **Sugiyama слоест layout**:
    един възел на изискване, ребра `Родител:` и `Зависи от:` (case-insensitive
    resolution), Kahn's algorithm върху dependency ребрата (фаза 1) с
    cycle-safe residual слой и `seen-set` guard (винаги терминира).
    Нерesolv-нати референции се записват като `danglingIds()` и НЕ стават
    ребра. Позициите се изчисляват от `DependencyGraphLayout` (фази 2 & 3).
  - `DependencyGraphLayout` (QtCore-only) — **Sugiyama фази 2 & 3** върху
    layering-а от `DependencyGraphData`:
    - **Фаза 2 — минимизация на кръстосванията (barycenter):**
      `orderLayers()` започва от ID-сортиран ред във всеки слой и прави
      4–6 sweep-а ляво→дясно / дясно→ляво, пренареждайки всеки слой по
      средната позиция на съседите в съседния слой; запазва се редът с
      най-малко кръстосвания (`crossingCount()` — двунивов брояч с инверсии).
      В ordering-а участват **всички** ребра (Parent + Dependency); цикличните
      ребра живеят в residual слоя (same-layer) и не дават междуслойни
      кръстосвания.
    - **Фаза 3 — координати:** `assignCoordinates()` разпределя слоевете по X
      (`x = layer * 260`, разширено при широки заглавия — размерът на възела
      се носи от `GraphNode::width`) и редовете по Y
      (`y = row * 110`) с вертикално центриране на всеки слой спрямо
      най-високия (offset = `(maxLayerHeight - layerHeight) / 2` — винаги
      неотрицателен).
    - Детерминизъм: tie-break-ът е case-insensitive ID + req index; два
      `build()`-а на едни и същи данни дават идентични позиции.
  - `DependencyGraphWidget`/`DependencyGraphScene` (QtWidgets) — `QGraphicsScene`
    с movable rounded-rect възли (ID + title), `QGraphicsPathItem` ребра със
    стрелки (dashed = Parent, solid = Dependency), wheel zoom върху
    `QGraphicsView`, drag (`ItemIsMovable`) и **двойно кликане** →
    `navigateRequested(id)` — връща потребителя в tree tab и селектира
    изискването.
  - **Навигация в графа (REQ-SW-PL-001, 2026-11-16):** ред за търсене над
    изгледа (``QLineEdit`` + „Следващ“ + брояч `3 / 12`) филтрира по ID **или**
    заглавие, без значение от регистъра; Enter/„Следващ“ обикаля попаденията и
    всяко се центрира и приближава в изгледа (при нужда `resetTransform()` до
    100 %), Escape чисти маркировката. **Единичното кликане вече само
    селектира**: избраният възел получава ореол, всичките му ребра (входящи и
    изходящи) се удебеляват и взимат цвета на статуса на източника, преките
    съседи остават със среден акцент, а останалите възли/ребра се затъмняват
    (`opacity` 0.3/0.18); клик върху празно платно или Escape чисти. Tooltip на
    възел: ID, заглавие, статус, брой зависимости/родители и валидационните
    проблеми на изискването (досега `issues` се изхвърляха). „Покажи всичко“ =
    fit, „Нулирай“ = 100 % + изчистване на търсенето и селекцията.
  - Цветово кодиране (hex-only, Qt5/Qt6-safe): border = статус — една таблица
    `DependencyGraphScene::statusStyles()` (ACTIVE `#2E7D32`, IMPLEMENTED
    `#1565C0`, DONE `#757575`, CANCELLED `#C62828`, BACKLOG `#EF6C00`), fill =
    приоритет (High по-тъмен / Medium среден / Low по-светъл). Легендата е
    overlay в долния ляв ъгъл на изгледа, построена от същата таблица (плюс
    приоритетните квадратчета); отделен warning label при dangling references.

  - **Ребрата следват възлите при влачене (2026-08-02):** ребрата са
    `DependencyGraphEdgeItem` (държат `from`/`to`), преизчислявани от
    `updateGeometry()` по текущите `scenePos()` + `boundingRect().center()` на
    възлите с реални половин-размери (`halfSizeAlongDirection`), вместо
    статичните пътища с твърд `fromRadius = 60.0`. `DependencyGraphNodeItem`
    вече има `itemChange()` override → `positionChanged` сигнал, свързан към
    `updateGeometry()`. `DependencyGraphView::mousePressEvent` превключва към
    `NoDrag` само при натискане върху движим елемент — плъзгането на възел
    работи с мишката, а празното място запазва scroll-hand панорамирането.
    Изгледът се пре-фитва върху сцената при `resizeEvent`/`showEvent`
    (auto-fit, изключван от wheel zoom), вместо да остава с размер от
    пре-resize viewport-а; `setSceneRect` се преизчислява след движение.

  Тестове: `tests/plugins/requirements_manager/test_graph.{h,cpp}` — TestGraph
  (6 теста) + `tests/plugins/requirements_manager/test_graph_layout.{h,cpp}` —
  **TestGraphLayout (6 теста, Sugiyama фази 2 & 3**: `layersPreserved`,
  `crossingsReduced`, `deterministic`, `alignedAndCentered`,
  `cycleResidualLayerStable`, `parentEdgesDoNotBreakLayering`) в shared binary
  `requirements_manager_tests`;
  `tests/plugins/requirements_manager/test_graph_widget.{h,cpp}` — GUI binary
  `requirements_manager_gui_tests` (2 регресионни слота: `edgeFollowsNodeMove`,
  `fitsViewportAfterResize`, offscreen).
  **Актуален брой (към 2026-11-22):** `ctest -N` в `build_qt6/` дава **6** теста за
  плъгина — `requirements_manager_tests`, `…_matrix_tests`, `…_exporter_tests`,
  `…_gui_tests`, `…_widget_tests`, `…_ideas_tests`; по `-functions` те са **108**
  тестови функции (43+6+5+10+30+14), и шестте минават на Qt5 и Qt6
  (`ctest -R requirement` → 6/6 PASS).

#### Работен плот: чернови, дати и колони (REQ-SW-PL-099 — REQ-SW-PL-107)

- **Табовете са четири:** `Requirements` (дърво + преглед/редактор в един панел),
  `Dependency Graph`, `Traceability` и `Идеи`; последният се показва само когато
  `IdeaReader` е намерил поне една идея (`QTabWidget::setTabVisible`), не като празен таб.
- **Колони и сортиране:** `RequirementsModel` дава осем колони — `ID`, `Title`,
  `Status`, `Priority`, `Assignee`, `Repo`, `Създадено`, `Възраст`. Сортирането
  живее в `RequirementsSortProxyModel` (`QTreeView::setSortingEnabled(true)`,
  начално по `ID` възходящо): разделите `active`/`archive` остават в реда на модела,
  а вътре в тях редовете се подреждат по щракнатата колона (низходящо обръща само
  редовете, не разделите). `Възраст` се сравнява **числово** през `AgeDaysRole` —
  иначе „12 дни“ сортира преди „9 дни“; неизвестна възраст (-1) се групира в края.
- **Дати и възраст:** `RequirementDates` приема само истинска ISO дата
  (`isValidIsoDate()`: `YYYY-MM-DD` + `QDate::fromString`, значи `2026-02-30` не
  минава). `Създадено` е полето `- **Създадено:**` (алиас `- **Дата:**`), `Възраст`
  е цели дни („—“ при липсваща/невалидна дата), прегледът показва
  „2026-11-21 · преди 12 дни“. Чернова, по-стара от `kStaleDraftDays = 14`, се
  оцветява в warning цвят `#C07A00` (`RequirementsModel::staleDraftColour()` през
  `Qt::ForegroundRole`, без delegate). Невалидната дата е Warning във валидатора
  (`датата '…' не е YYYY-MM-DD`), не Error — стар файл с лоша дата остава четим.
- **`Ревизия` и `Базова линия`:** `- **Ревизия:** N` расте с всеки ред в `## История`
  и се показва в заглавката на прегледа заедно с `- **Одобрено:**` („ревизия N“ щом
  има номер) и `- **Базова линия:** <дата>, <клон> (ревизия N)`; когато
  `Ревизия > одобрена`, заглавката казва изрично „ревизия N не е одобрена —
  имплементацията е блокирана“.
- **Прегледът е целият файл, не извадка:** `RequirementPreview::render()` строи HTML
  заглавка от парснатите полета (статус, ревизия, приоритет, отговорник, създадено +
  възраст, Одобрено, Базова линия, Repo, Фази, Произход/Родител/Деца/Зависи
  от/Зависими от) и след нея вмъква **цялата** Markdown на файла през
  `QTextDocument::setMarkdown` (Qt 5.14+; на Qt5 блок по блок, за да не се губят
  форматите).
- **Статуси и цвят:** речникът е `DRAFT ACTIVE IMPLEMENTED DONE CANCELLED BACKLOG`
  (`RequirementsValidator::statusVocabulary()`, същият като `VOCAB` в
  `validate-traceability.sh`). Графът оцветява рамката по статус от една таблица —
  `DependencyGraphScene::statusStyles()`: `DRAFT` `#6A1B9A`, `ACTIVE` `#2E7D32`,
  `IMPLEMENTED` `#1565C0`, `DONE` `#757575`, `CANCELLED` `#C62828`, `BACKLOG`
  `#EF6C00`, непознат статус `#546E7A`. `DRAFT` в `archive/` е валидаторска грешка
  (чернова в архива е противоречие).
- **Присъдите по чернова** (`refreshActionState()` ги включва само за `DRAFT` в
  `active/`; всички работят по **ID**, не по запазен път — `resolveRequirementFile()`
  прави нов обход на дървото, защото идентичността е H1, не пътят):
  - **„Приеми“** → `RequirementsParser::approveDraft()`: `DRAFT → ACTIVE`, редът
    `> **Чернова…**` се маха, добавя се ред в `## История` и — **само тук** — ред
    `- **Одобрено:** <дата>, потребител (ревизия N)`, където N е ревизията след
    bump-а. Пита се потвърждение (одобрението разрешава имплементация); върху
    не-чернова е успешен no-op, така че повторно приемане не предатира файла.
  - **„За корекция“** → `requestChangesDraft()`: добавя
    `| кръг | дата | за корекция | бележка |` в `## Ревю на черновата`; статусът
    **остава `DRAFT`**, бележката е задължителна.
  - **„Откажи“** → `rejectDraft()`: `CANCELLED`, ред в ревюто, ред в `## История` и
    преместване в `archive/` (с второ потвърждение — единственото необратимо).
  - **„Промени договора“** → `startContractChange()` (`ACTIVE`/`IMPLEMENTED`):
    връща `DRAFT`, закача одобрението за приетата ревизия
    (`contentWithSealedApproval`) и пише причината в `## История`.
- **Броячи на собственика** (под дървото, преизчисляват се при всяко зареждане,
  никъде не се записват): `чакат теб: N · за корекция: M` — N са чернови без присъда,
  M са с последна присъда „за корекция“ (`RequirementsParser::lastDraftVerdict`), а
  tooltip-ът казва от колко дни чака най-старата и коя е; `кандидати за DONE: N` —
  IMPLEMENTED изисквания, на които портата за DONE не липсва нищо, с ID-тата в
  tooltip-а. Редът на кандидата носи `✓` до ID-то и зеления `#1E7B34`.
- **Животът на файловете:** `QFileSystemWatcher` по **директории** (не е рекурсивен —
  всяко ниво е отделен запис, `rebuildWatchedPaths()`) с debounce 300 ms, защото
  `git pull` пренаписва папка, не файл: външна промяна влиза в дървото без рестарт.
- **Валидационният отчет се копира:** `ValidationDialog` има „Копирай“ (Ctrl+C →
  Markdown bullets от `ValidationReport::issuesAsMarkdown`) и „Копирай като справка“
  (`asStatusReport` — с дата и брой); ред с ID навигира до изискването.
- **Пазачите четат същото** (частното repo, ниво 0): `check-req-history` (смяна на
  статус без ред в `## История`), `check-req-approval` (изискване с последна присъда
  „за корекция“ не се цитира от клон/комит/код), `check-req-revision` (`Ревизия` >
  одобрената), `check-req-done` (предпоставките на `DONE` по цялото дърво, с воден
  дълг), `check-idea-promotion` (идея без запис за промоция) и `preflight-req`
  (един ред преди работа: статус · ревизия · одобрена · присъда · AC).

#### Multi-Repository Requirements View (REQ-SW-PL-012 — merged view)

От 2026-08-04 плъгинът може да показва requirements от НЯКОЛКО repo-та наведнъж:

- **Discovery:** `RequirementsParser::discoverRepoRoots()` — върви нагоре от
  директорията на бинарния файл до първия repo root (съдържащ
  `DevelopmentProcess/requirements`), после сканира ПАРЕНТ директорията за
  съседни директории със същата структура. Връща canonical absolute paths,
  дедуплицирани и сортирани. Никъде в кода НЕ са захардкодени пътища.
- **Merge:** `RequirementsParser::parseDirectories(QVector<RequirementRoot>)` —
  всеки root се парсва с `parseDirectory()`, всяко изискване получава
  `Requirement::repo` (от ID префикса: `REQ-SW-*` → `public`, друг `REQ-*` →
  `private`, останалите → `other`), резултатът се stable-sort-ва по
  (id, repo). Бутонът става "Add requirements folder…" (APPEND root, не
  replace); статус линия "N roots loaded".
- **Анотации:** референции като `REQ-SW-PL-013 (публично)` / `(частно)` се
  нормализират до bare ID за resolution, но оригиналният текст се пази в
  `Requirement::dependencyHints` — валидаторът предупреждава (Warning) при
  несъответствие между анотацията и реалния repo на target-а.
- **Shared repo filter:** един `QComboBox` ("All repos" + "public" + "private"
  + по един entry на root при различен label). Widget-ът пази ПЪЛНИЯ набор за
  валидация/preview/actions; ФИЛТРИРАНИЯТ поднабор захранва tree/model, graph
  и matrix. Матрицата НЯМА собствен repo combo.
- **Repo column:** в дървото и traceability matrix-а; "Repo:" линия в preview.
- **Graph:** `GraphNode.repo`; resolution-ът в `DependencyGraphData::build()` е
  repo-aware (same-repo match печели, fallback към първия match) — cross-tree
  ребрата се резолват детерминистично. Дублиран ID в два repo-та е валидатор
  **Error**.
- **Верификация:** Qt5/Qt6 builds + offscreen smoke — приложение с
  RequirementsManager показва 35 merged requirements от двата repo-та
  (частния и публичния). Unit тестове за новите пътища са
  **отложени по решение на потребителя** (съществуващите тестове продължават
  да се компилират; AC не са mark-нати като verified).

#### Requirements Search Engine (REQ-SW-PL-011)

От 2026-08-04 Requirements Manager има full-text search над изискванията:

- **Клас:** `RequirementsSearchEngine.{h,cpp}` (QtCore-only, без `Q_OBJECT` —
  същия стил като `RequirementsValidator`, директно unit-testable).
  `filter()` приема структурираните `Requirement` записи и връща
  case-insensitive multi-term (AND) подмножество; `normalizedText()` изгражда
  lowercased searchable blob (id, title, description, acceptance criteria,
  traceability, commits, code, tests, parentId, dependencies, status, priority,
  assignee, repo, section, fileName, date) — **НЕ индексира** `rawContent` и
  `dependencyHints` (архитектурното правило: search консумира структурирания
  data source, никога не парсва markdown наново).
- **Field prefixes:** `id:`, `status:`, `priority:`, `assignee:`, `repo:`,
  `section:` — split на ПЪРВИЯ colon; непознат key (напр. `http://`) се третира
  като full-text term.
- **UI:** `QLineEdit` с clear button + debounce `QTimer` (~150 ms) в
  `RequirementsWidget`; `applyViewFilters()` композира repo филтъра
  (`filterRequirementsByRepo` / root-path prefix) със search-а
  (`RequirementsSearchEngine::filter`). И трите изгледа — tree/model, graph и
  matrix — консумират ЕДНО и също филтрирано подмножество; FULL set остава за
  validation/preview/edit/save/archive (еднаква архитектура като PL-012).
- **Relations search:** тъй като `parentId` и `dependencies` са част от
  normalized blob-а, въвеждането на родител/dependency ID намира свързаните
  изисквания (AC3).
- **Верификация:** Qt5/Qt6 builds + offscreen smoke (search сужава tree rows;
  `status:DONE`; clear възстановява full set; repo filter + search combined).
  Unit тестове са **отложени по решение на потребителя**.

#### Phase Status Indicators in the Main View (REQ-SW-PL-017)

От 2026-08-06 preview панелът на главния изглед (Requirements tab) показва фазова
прогресия за всяко изискване: „Архитектура ✓/✗ · Имплементация ✓/✗ · Тестове
✓/✗", изведена от проследимост полетата на изискването:

- Архитектура/Дизайн ← `Документация:`
- Имплементация ← `Код:`
- Тестване ← `Тестове:`

Семантика: празно/whitespace/„—" поле = ✗ (не е записано/направено), непразно
поле = ✓ (записано). Индикаторите са **информативни** — „✓" означава *записано*
в проследимостта, **не** *верифицирано* (непразно ≠ проверено/работещо). Статусът
остава грубия gate: `DONE` продължава да изисква пълна верификация (Qt5/Qt6
builds + unit тестове + headless smoke test) по RDD-PROCESS.md. Индикаторите не
променят статус, валидатор или lifecycle логика.

Известно следствие: изисквания DONE без `Документация:` ред (напр. PL-013/014/015)
показват „Архитектура ✗" в главния изглед — коректно според семантиката
„записано ≠ верифицирано".

- **Верификация:** Qt5/Qt6 builds. Unit тестове са **отложени по решение на
  потребителя** (standing instruction: имплементации без тестове до ново
  нареждане).

#### Панел „Идеи“ (REQ-SW-PL-095) — извън валидатора

Регистърът на идеите се вижда в четвърти таб **„Идеи“**, но не е част от
изискванията и това е структурно, не по споразумение:

- **Четецът е отделен:** `IdeaReader` (+ `Idea`, `IdeaHeaderKeys`) обхожда само
  `<root>/DevelopmentProcess/plans/ideas/` и `<root>/DevelopmentProcess/ideas/`
  под корените, които мениджърът вече е отворил; `RequirementsParser` не знае за
  идеи. Флаг в парсера би върнал класа грешки „валидаторът брои различно от
  това, което е обходил“.
- **Хедърът се разпознава толерантно:** `> Статус: X · Добавена: Y · Следващ
  преглед: Z`, полета с `·` или `|`, произволен ред, `**удебелени**` ключове;
  заглавието е първият `# ` ред, приложенията се **броят** в братската
  `<IDEA>/attachments/`. Файл с IDEA id и без заглавие се пропуска с един
  `qCWarning`; README-то на регистъра — с `qCDebug`.
- **Табът се скрива при нула идеи** (не празен таб), сортира се по всяка колона
  през `IdeaFilterProxyModel` и се търси по ID/заглавие; прегледът минава през
  същия `RequirementPreview`.
- **Промотиране:** „Създай изискване от тази идея“ отваря същия
  `NewRequirementDialog` с попълнени заглавие и описание; при приемане REQ
  файлът носи `- from_idea: IDEA-NNN`, а идеята — отделен ред
  `> **Промотирана:** REQ-…` (`QSaveFile`, останалите байтове непокътнати). Отказ
  не пише нищо.
- **Връзката се вижда (REQ-SW-PL-098):** колоната **„Изискване“** показва
  `REQ · статус` за промотираните идеи (клик отваря изискването; празно = „още не
  е промотирана“), детайлите на изискването имат ред **„Произход“** с идеята, а
  графът рисува идеята като **пунктиран** възел до изискването си. Източникът е
  един — първият ред на идеята (`Промотирана:` / `Изискване:`), който
  `IdeaReader` чете в `Idea::promotedId`; `RequirementsValidator::validateIdeaLinks()`
  проверява същите три правила като `scripts/check-idea-promotion.sh`.

#### Кой валидатор за какво отговаря

Изискванията се проверяват от **два** инструмента. Всеки има своя предмет и не
бива да измисля трети отговор:

| Инструмент | Какво е authority | Какво проверява |
|---|---|---|
| CLI `scripts/validate-traceability.sh` | **проследимост** | матрица, коммити/хешове, кодови пътища, cross-reference-и (иска git и двете repo-та) |
| GUI `RequirementsValidator` (`requirements_manager`) | **полета на изискването** | `id`, `status` (речникът с `DRAFT`), зона (active/archive), acceptance criteria, `Родител:`/`Зависи от:`/`Деца:`, ISO дата на `Създадено:`, връзката идея ↔ изискване |

- **Един обхват:** и двата четат само `DevelopmentProcess/requirements/`
  (`active/` + `archive/`), никога целия repo root — драфт в `plans/` не става
  „изискване“, което CLI-ят не познава.
- **Един речник:** `DRAFT ACTIVE IMPLEMENTED DONE CANCELLED BACKLOG`; `DONE НА КЛОНА` =
  `IMPLEMENTED`. Дефиниран е на две места (`VOCAB` в скрипта,
  `RequirementsValidator::statusVocabulary()`) и се променя в един комит.
- **Общите правила дават един и същ резултат:** зона (`ACTIVE` в `archive/`,
  `DONE`/`CANCELLED` в `active/` — `IMPLEMENTED` е законен в двете) и
  `DONE` с неадресиран AC (⛔/⏸ = документирано отлагане → Warning).
- **Разделението е по необходимост, не по вкус:** матрица, хешове и кодови
  пътища искат git и второто repo — GUI ги няма; затова те са само в CLI-я.
- **Референциите се парсват по ID:** `REQ-<PREFIX>-<NNN>` (+ анотация в скоби),
  split само по запетаи на топ-ниво. Проза в скоби не е референция, а
  non-REQ документ (`ADR-AI-013`) се отчита като Warning, не като липсващо
  изискване.

## Shared Components

- **NodeEditorWidget** — вграден в `node_editor_ide/NodeEditorWidget.{h,cpp}` (вече НЕ е отделна библиотека)

## External Libraries

- **nodeeditor** (`src/plugins/external_libs/nodeeditor/`) — Node editor library (git submodule) → **`QtNodesCore`** (model-only, QtCore+QtGui) + **`QtNodes`** (QtWidgets canvas)
- **qtrest_lib** (`src/plugins/external_libs/qtrest_lib/`) — REST API client (git submodule)

## Architecture

### Plugin Loading Flow

```
Daqster App → QPluginManager::SearchForPlugins()
  → сканира директории за .so файлове
  → QPluginLoader зарежда всеки .so
  → QPluginInterface конструктора попълва PluginDescription
  → PluginDescription PLUGIN_TYPE_NAME се използва за GUI групиране
```

### Capability Discovery

Външните плъгини се откриват чрез `QPluginManager::instances(IID)`:

```cpp
// node_editor_ide открива INodeProvider плъгини:
QObjectList providers = pm->instances(INodeProvider_IID);
for (QObject* obj : providers) {
    auto* provider = qobject_cast<INodeProvider*>(obj);
    provider->registerNodes(registry);
}
```

### Plugin Classification

Класификацията на плъгините в PluginManager GUI идва от `PluginDescription::PLUGIN_TYPE_NAME`:

| PLUGIN_TYPE_NAME | Група в PluginManager GUI |
|------------------|--------------------------|
| `"Applications"` | Applications |
| `"Node Providers"` | Node Providers |
| (празно) | Plugins |

### Plugin Interface Hierarchy

```
QPluginInterface          ← Qt plugin factory (Q_PLUGIN_METADATA)
  └── CreatePluginInternal() → QBasePluginObject

QBasePluginObject         ← Runtime plugin object (QObject)
  ├── Initialize() / DeInitialize()
  └── Може да имплементира capability интерфейси

INodeProvider             ← Standalone capability interface (Q_DECLARE_INTERFACE)
  └── registerNodes(NodeDelegateModelRegistry&)
```

**Няма базов abstract клас между QBasePluginObject и capability интерфейсите.**
Capability интерфейсите (INodeProvider) са standalone — `QBasePluginObject` наследниците ги имплементират директно чрез multiple inheritance:

```cpp
class NodeditorNodesCoreObject : public QBasePluginObject, public Daqster::INodeProvider
{
    Q_OBJECT
    Q_INTERFACES(Daqster::INodeProvider)
};
```

## Plugin Discovery

Default search path:
```
<install_dir>/plugins/Daqster/
```

Може да добавиш допълнителни пътища чрез `QPluginManager::AddPluginsDirectory()`.

Environment variables:
- `DAQSTER_PLUGIN_DIR` — Една директория за плъгини
- `DAQSTER_PLUGIN_PATH` — Множество директории (разделени с `:`)

## Development Guide

Виж [PluginDevelopment.md](./PluginDevelopment.md) за стъпки как да създадеш нов плъгин.

## Детайлни документи

- [Plugin Development](./PluginDevelopment.md)
- [Node Editor IDE](../../plugins/node_editor_ide/README.md)
- [Nodeditor Nodes](../../plugins/nodeditor_nodes/README.md)
- [Node Editor (подсистема)](../node_editor/README.md)
- [Capabilities](../capabilities.md)
