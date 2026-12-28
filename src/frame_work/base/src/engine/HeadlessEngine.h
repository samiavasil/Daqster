#pragma once

#include <QPluginManager.h>
#include <capabilities/INodeProvider.h>
#include <capabilities/IStoppable.h>
#include <capabilities/IStartable.h>
#include <capabilities/IRuntimeHost.h>   // ControlPlaneOptions (REQ-SW-PL-054)
#include "RuntimeController.h"

#include "Scene/ArrayGraphModel.h"

#include <QtNodes/NodeDelegateModel>
#include <QtNodes/NodeDelegateModelRegistry>
#include <QtNodes/DataFlowGraphModel>

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QHash>
#include <QSet>
#include <memory>
#include <vector>

namespace Daqster {

class ControlPlaneServer;

/**
 * @brief Headless engine for running flows without GUI.
 * 
 * Uses QCoreApplication event loop, loads .flow files, instantiates node models
 * via the plugin registry, connects them, and manages their lifecycle via
 * IStartable/IStoppable interfaces. Integrates with ShutdownHandler for
 * graceful shutdown.
 */
// FRAMEWORK_CORE_EXPORT: RuntimeHostHeadlessPluginObject constructs a HeadlessEngine
// (cross-DLL). A QObject subclass carries a vtable and a staticMetaObject, both
// DATA symbols; WINDOWS_EXPORT_ALL_SYMBOLS emits only the __imp_ form of those
// in the import library, so a consumer without explicit markup fails to link on
// Windows. Linux cannot surface this (undefined symbols resolve at dlopen).
class FRAMEWORK_CORE_EXPORT HeadlessEngine : public QObject, public RuntimeController
{
    Q_OBJECT
public:
    explicit HeadlessEngine(QObject* parent = nullptr);
    ~HeadlessEngine() override;

    /**
     * @brief Load and run a flow file.
     * @param flowPath Path to the .flow file.
     * @return true on success, false on error.
     */
    bool loadFlow(const QString& flowPath);

    /**
     * @brief Stop all running nodes (calls IStoppable::stop()).
     */
    void stopAllNodes();

    /**
     * @brief Get the graph model for inspection.
     */
    QtNodes::DataFlowGraphModel* graphModel() const { return m_graphModel.get(); }

    /**
     * @brief Get the node registry.
     */
    QtNodes::NodeDelegateModelRegistry* registry() const { return m_registry.get(); }

    // ── Remote control plane (REQ-SW-PL-054) ─────────────────────────────
    /**
     * @brief Start the HTTP control plane described by @p options.
     *
     * Returns false (without listening) when the options are unsafe or the
     * bind fails, so the caller can fail loudly.
     */
    bool startControlPlane(const ControlPlaneOptions& options, QString* errorMessage = nullptr);

    /// Stop the control plane if it is running. Safe to call more than once.
    void stopControlPlane();

    bool controlPlaneEnabled() const;

    // ── RuntimeController (used by ControlPlaneServer) ───────────────────
    QVector<NodeInfo> nodes() const override;
    QVector<NodeTypeInfo> nodeTypes() const override;
    QVector<ConnectionInfo> connections() const override;
    bool nodeConfig(quint64 nodeId, QJsonObject& out) const override;
    bool setNodeConfig(quint64 nodeId, const QJsonObject& config) override;
    QJsonObject nodeDetail(quint64 nodeId) const override;
    bool startNode(quint64 nodeId) override;
    bool stopNode(quint64 nodeId) override;
    quint64 createNode(const QString& type, double x, double y,
                       const QJsonObject& config,
                       QString* errorMessage = nullptr) override;
    bool removeNode(quint64 nodeId, QString* errorMessage = nullptr) override;
    bool setNodePosition(quint64 nodeId, double x, double y) override;
    bool setNodeLabel(quint64 nodeId, const QString& label, bool visible) override;
    bool addConnection(const ConnectionInfo& connection,
                       QString* errorMessage = nullptr) override;
    bool removeConnection(const ConnectionInfo& connection) override;
    QJsonObject flowJson() const override;
    bool saveFlow(const QString& path, QString* errorMessage = nullptr) override;
    QJsonObject nodeSchema(quint64 nodeId) const override;
    QJsonObject typeSchema(const QString& type) const override;
    bool reloadFlow(const QJsonObject& flow, QString* errorMessage = nullptr) override;

    /// Problems from the last load (REQ-SW-PL-082), `{}` when it was clean.
    /// Non-empty means the scene is loaded but deliberately not started.
    QJsonArray lastSceneProblems() const override { return m_lastSceneProblems; }

    /**
     * @brief Close the scene: stop every node, notify the plugins, free the graph.
     *
     * `POST /api/flow/close` (REQ-SW-PL-078). The order is the whole contract:
     * `IStoppable::stop()` on every node (sources first), then
     * `ISceneLifecycle::onSceneClosed()` per plugin, and only then are the node
     * models destroyed — a model must never be destroyed while running.
     *
     * Idempotent: closing a scene that was never opened, or closing twice, is a
     * successful no-op. Model weights a plugin keeps warm by design survive
     * (that is the plugin's close policy, not the host's decision).
     *
     * @param errorMessage Filled when the close could not complete (currently
     *                     never — the method reports no-op through the log).
     * @return true when the scene is closed (including the no-op case).
     */
    bool closeFlow(QString* errorMessage = nullptr) override;

Q_SIGNALS:
    void flowLoaded(bool success);
    void nodeStarted(QtNodes::NodeId nodeId);
    void nodeStopped(QtNodes::NodeId nodeId);
    void nodeConfigChanged(QtNodes::NodeId nodeId);
    // Graph mutations (REQ-SW-PL-063 AC13)
    void nodeCreated(QtNodes::NodeId nodeId);
    void nodeDeleted(QtNodes::NodeId nodeId);
    void nodeMoved(QtNodes::NodeId nodeId);
    void connectionCreated(quint64 outNodeId, int outPortIndex, quint64 inNodeId, int inPortIndex);
    void connectionDeleted(quint64 outNodeId, int outPortIndex, quint64 inNodeId, int inPortIndex);
    void errorOccurred(const QString& message);

private:
    // Plugin manager and registry
    Daqster::QPluginManager* m_pluginManager = nullptr;
    std::shared_ptr<QtNodes::NodeDelegateModelRegistry> m_registry;
    std::unique_ptr<Daqster::ArrayGraphModel> m_graphModel;

    // Flow UI section (for autoStart, etc.)
    struct NodeUi {
        bool deembedded = false;
        int workspace = 0;
        struct Geometry { int x=0, y=0, w=0, h=0; bool maximized=false; } geometry;
        bool autoStart = false;
    };
    struct WorkspaceUi {
        int id = 0;
        NodeUi::Geometry geometry;
        bool tabbed = true;
    };
    struct UiSection {
        int version = 1;
        std::vector<WorkspaceUi> workspaces;
        QHash<QtNodes::NodeId, NodeUi> nodes;
    };
    UiSection m_uiSection;

    // Node lifecycle
    QHash<QtNodes::NodeId, bool> m_autoStartNodes;
    QHash<QtNodes::NodeId, bool> m_runningNodes;

    /// Problems from the last load (REQ-SW-PL-082). Non-empty ⇒ the scene is up
    /// but its autoStart nodes were left stopped.
    QJsonArray m_lastSceneProblems;

    // Remote control plane (REQ-SW-PL-054)
    std::unique_ptr<ControlPlaneServer> m_controlPlane;

    // Helpers
    bool registerNodes();
    bool validateFlow();
    bool buildGraphModel();
    /// Read and parse @p flowPath into @p sceneJson — **without applying it**.
    ///
    /// Split from the application (REQ-SW-PL-082) so a host can refuse an
    /// unreadable or refused scene before it stops the one that is running.
    bool parseFlowFile(const QString& flowPath, QJsonObject* sceneJson);
    /// Pre-open report for @p sceneJson (REQ-SW-PL-082).
    ///
    /// Stores the verdict in `m_lastSceneProblems` and, when it is not empty,
    /// logs one warning per problem and emits `errorOccurred()` with
    /// `sceneOpeningMessage()`. A verdict never blocks the load — it only
    /// suppresses `autoStartNodes()` („зарежда, маркира, не стартира").
    ///
    /// @return true when the scene may be started (no problems reported).
    /// @param scenePath File the scene came from, or empty for an in-memory
    ///                  flow — handed to the plugins so they can find a
    ///                  `project.json` next to it (REQ-SW-PL-082).
    bool recordSceneOpening(const QJsonObject& sceneJson, const QString& scenePath);
    /// Apply an already-parsed scene object (shared by loadFlow and reloadFlow).
    /// @param scenePath File the scene came from, or empty when it has none.
    bool applySceneJson(QJsonObject sceneJson, const QString& scenePath = QString());
    bool parseUiSection(const QJsonObject& sceneJson);
    void autoStartNodes();
    /// Marks @p nodeIds stopped and emits `nodeStopped()` for each (REQ-SW-PL-063
    /// AC13: the control plane streams these events).
    void announceStopped(const QVector<QtNodes::NodeId>& nodeIds);
    void connectNodes(const QJsonArray& connectionsJson);
    QtNodes::NodeDelegateModel* createNodeModel(const QString& modelName, const QJsonObject& nodeJson);
    QJsonObject serializeUiSection() const;
};

} // namespace Daqster