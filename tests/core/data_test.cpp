#include <qeltest/test.h>

#include <QEloquent/data.h>
#include <QEloquent/model.h>
#include <QEloquent/metaobject.h>
#include <QEloquent/metaproperty.h>

#include <QEloquent/private/metaproperty_p.h>

#include <QString>

class DataTest : public Test {};

using QEloquent::MetaValue;
using QEloquent::AbstractData;
using QEloquent::Data;
using QEloquent::Uuid;
using QEloquent::Timestamp;

class TestModel : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(Timestamp createdAt MEMBER createdAt)

    QELOQUENT_MODEL(TestModel)

public:
    int id = 0;
    Timestamp createdAt;
};

TEST_F(DataTest, dateTimeTypesSucceed)
{
    const QVariant now(QDateTime::currentDateTimeUtc().toString());

    // Simulate QDateTime property
    const QMetaType dateTime = QMetaType::fromType<QDateTime>();
    ASSERT_TRUE(MetaValue::matchBasicString<QDateTime>(now, dateTime));
    ASSERT_FALSE(MetaValue::matchBasicString<Data<QDateTime>>(now, dateTime));
    ASSERT_FALSE(MetaValue::matchBasicString<Timestamp>(now, dateTime));
    ASSERT_TRUE(MetaValue::matchString<QDateTime>(now, dateTime));

    // Simulate Data<QDateTime> property
    const QMetaType dateTime2 = QMetaType::fromType<Data<QDateTime>>();
    ASSERT_TRUE(MetaValue::matchBasicString<Data<QDateTime>>(now, dateTime2));
    ASSERT_FALSE(MetaValue::matchBasicString<QDateTime>(now, dateTime2));
    ASSERT_TRUE(MetaValue::matchBasicString<Timestamp>(now, dateTime2));
    ASSERT_TRUE(MetaValue::matchString<QDateTime>(now, dateTime2));

    // Simulate Timestamp property
    const QMetaType timestamp = QMetaType::fromType<Timestamp>();
    ASSERT_TRUE(MetaValue::matchBasicString<Timestamp>(now, timestamp));
    ASSERT_TRUE(MetaValue::matchBasicString<Data<QDateTime>>(now, timestamp));
    ASSERT_FALSE(MetaValue::matchBasicString<QDateTime>(now, timestamp));
    ASSERT_TRUE(MetaValue::matchString<QDateTime>(now, timestamp));
}

TEST_F(DataTest, dateTimeWriteSucceed)
{
    QEloquent::MetaProperty prop = QEloquent::MetaObject::from<TestModel>()->creationTimestamp();
    ASSERT_TRUE(prop.isValid());

    const QDateTime nowTime = QDateTime::currentDateTimeUtc();
    const QVariant now(nowTime.toString());

    TestModel instance;
    ASSERT_TRUE(prop.write(&instance, now));

    const QVariant otherNow = prop.read(&instance);
    ASSERT_TRUE(otherNow.metaType().isValid());
    ASSERT_EQ(TEST_STR(otherNow.metaType().name()), TEST_STR(QMetaType::fromType<QDateTime>().name()));

    const QDateTime otherNowTime = otherNow.toDateTime();
    TEST_CMP_DATETIMES(nowTime, otherNowTime, 1000);
}

#include "data_test.moc"