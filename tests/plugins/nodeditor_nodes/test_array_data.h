#ifndef TESTARRAYDATA_H
#define TESTARRAYDATA_H

#include <QtTest/QtTest>

/**
 * @brief Unit tests for the generic typed container ArrayData
 * (REQ-SW-PL-112).
 */
class TestArrayData : public QObject
{
    Q_OBJECT

private slots:
    void typeIdIsElementTyped();
    void emptyTypedContainerCarriesItsType();
    void wrapProducesOneElementContainer();
    void itemsPreserveOrderAndTimestamps();
    void nullWrapReturnsNull();
    void helpersRecognizeArrayTypes();
    void maxItemsAndElementTypeIdAreExposed();
    void maxItemsDropsOldestItems();
    void containerIsNotCopyable();
};

#endif // TESTARRAYDATA_H
