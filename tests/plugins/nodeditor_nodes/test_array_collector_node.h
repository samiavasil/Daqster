#ifndef TESTARRAYCOLLECTORNODE_H
#define TESTARRAYCOLLECTORNODE_H

#include <QtTest/QtTest>

/**
 * @brief Behavioural tests for the generic bounded collector node
 * ArrayCollectorNode (REQ-SW-PL-112).
 */
class TestArrayCollectorNode : public QObject
{
    Q_OBJECT

private slots:
    // ── contract with the graph model ─────────────────────────────────────
    void portsAndDataTypes();
    void defaults();
    void elementTypeLatchesOnFirstElement();
    void embeddedWidgetIsNull();
    void nameAndCaption();

    // ── overflow policies ─────────────────────────────────────────────────
    void slidingModePublishesWhenFullThenEveryElement();
    void slidingBufferNeverGrowsBeyondSize();
    void chunkModeEmitsThenClears();
    void intervalModeEmitsAtMostOncePerInterval();

    // ── zero-copy / counters ──────────────────────────────────────────────
    void itemsShareTheInputSharedPointers();
    void countersExposeCollectedEmittedDropped();

    // ── input validation ──────────────────────────────────────────────────
    void nullInputClearsBufferAndInvalidates();
    void wrongElementTypeClearsBufferAndInvalidates();

    // ── configuration ─────────────────────────────────────────────────────
    void elementTypeCanBeChanged();
    void sizeChangeClampsAndTrims();
    void saveLoadRoundTrip();
    void untypedSaveKeepsLatchOnLoad();
    void paramsChangedEmittedOnLoad();
};

#endif // TESTARRAYCOLLECTORNODE_H
