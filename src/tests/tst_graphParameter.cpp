#include <QtTest/QtTest>

#include "math/graphParameter.h"

class TstGraphParameter : public QObject
{
    Q_OBJECT

private slots:
    void moveTo_coversTheRange()
    {
        GraphParameter parameter;
        QCOMPARE(parameter.positions(), 200);
        QCOMPARE(parameter.position(), 110);
        parameter.moveTo(0);
        QCOMPARE(parameter.value, -10.0);
        parameter.moveTo(100);
        QCOMPARE(parameter.value, 0.0);
        parameter.moveTo(200);
        QCOMPARE(parameter.value, 10.0);
        for (int position = 0; position <= parameter.positions(); ++position)
        {
            parameter.moveTo(position);
            QCOMPARE(parameter.position(), position);
        }
    }

    void setValue_beyondTheEnds_makesRoom()
    {
        GraphParameter parameter;
        parameter.setValue(50.0);
        QCOMPARE(parameter.value, 50.0);
        QCOMPARE(parameter.maximum, 50.0);
        QCOMPARE(parameter.minimum, -10.0);
        QCOMPARE(parameter.position(), parameter.positions());
        parameter.setValue(-3000.0);
        QCOMPARE(parameter.minimum, -3000.0);
        QCOMPARE(parameter.position(), 0);
        // One between two steps stays as it is.
        parameter.setValue(0.123);
        QCOMPARE(parameter.value, 0.123);
    }

    void setRange_picksASuitableStep()
    {
        GraphParameter parameter;
        parameter.setRange(0.0, 1.0);
        QCOMPARE(parameter.step, 0.005);
        QCOMPARE(parameter.value, 1.0);
        parameter.setRange(2.0, 3.0);
        QCOMPARE(parameter.value, 2.0);
        parameter.setRange(5.0, 5.0);
        QCOMPARE(parameter.maximum, 3.0);
    }

    void setStep_keepsTheLastPlaceAtTheMaximum()
    {
        GraphParameter parameter;
        parameter.setRange(0.0, 10.0);
        parameter.setStep(3.0);
        QCOMPARE(parameter.positions(), 4);
        parameter.moveTo(3);
        QCOMPARE(parameter.value, 9.0);
        parameter.moveTo(4);
        QCOMPARE(parameter.value, 10.0);
        QCOMPARE(parameter.position(), 4);
        parameter.setStep(1.0);
        QCOMPARE(parameter.positions(), 10);
        parameter.setStep(0.0);
        parameter.setStep(11.0);
        parameter.setStep(-1.0);
        QCOMPARE(parameter.step, 1.0);
        parameter.setStep(1e-9);
        QVERIFY(parameter.positions() <= 100000);
    }
};

QTEST_MAIN(TstGraphParameter)
#include "tst_graphParameter.moc"
