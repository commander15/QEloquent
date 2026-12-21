#ifndef COMPLEX_MODELS_H
#define COMPLEX_MODELS_H

#include <qeltest/simple/models.h>

#include <QEloquent/relation.h>

class Stock;
class Category;
class SaleItem;
class UserGroup;

class Product : public SimpleProduct
{
    Q_GADGET
    Q_CLASSINFO("orm:productIdField", "product_id")
    Q_CLASSINFO("orm:with+", "stock")
    Q_CLASSINFO("orm:append+", "fullDescription, priced")

    QELOQUENT_MODEL(Product)

public:
    Q_INVOKABLE QString fullDescription() const;
    Q_INVOKABLE QString priced() const;

    Q_INVOKABLE QEloquent::Relation<Stock> stock() const;
    Q_INVOKABLE QEloquent::Relation<Category> category() const;
};

class Stock : public SimpleStock
{
    Q_GADGET
    QELOQUENT_MODEL(Stock)

public:
    Q_INVOKABLE QEloquent::Relation<Product> product() const;
};

class Category : public SimpleCategory
{
    Q_GADGET
    Q_CLASSINFO("orm:append+", "productCount")

    QELOQUENT_MODEL(Category)

public:
    Q_INVOKABLE int productCount() const;
    Q_INVOKABLE QEloquent::Relation<Product> products() const;
    Q_INVOKABLE QEloquent::Relation<SaleItem> saleItems() const;
};

class User : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString email MEMBER email)
    Q_PROPERTY(QString password MEMBER password)

    Q_CLASSINFO("orm:table", "Users")
    Q_CLASSINFO("orm:hidden", "password")

    QELOQUENT_MODEL(User)

public:
    int id = 0;
    QString name;
    QString email;
    QString password;

    Q_INVOKABLE QEloquent::Relation<UserGroup> groups() const;
};

class UserGroup : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)

    Q_CLASSINFO("orm:table", "UserGroups")

    QELOQUENT_MODEL(UserGroup)

public:
    int id = 0;
    QString name;

    Q_INVOKABLE QEloquent::Relation<User> users() const;
};

class Sale : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(int number MEMBER number)
    Q_PROPERTY(double amount MEMBER amount)

    Q_CLASSINFO("orm:hidden", "sellerId");
    Q_CLASSINFO("orm:table", "Sales")

    QELOQUENT_MODEL(Sale)

public:
    int id = 0;
    int number = 0;
    double amount = 0.0;

    Q_INVOKABLE QEloquent::Relation<User> seller() const;
    Q_INVOKABLE QEloquent::Relation<UserGroup> groups() const;
};

class SaleItem : public QEloquent::Model
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(double unitPrice MEMBER unitPrice)
    Q_PROPERTY(int quantity MEMBER quantity)

    Q_CLASSINFO("orm:hidden", "saleId, productId");
    Q_CLASSINFO("orm:table", "SaleItems")

    QELOQUENT_MODEL(SaleItem)

public:
    int id = 0;
    double unitPrice = 0.0;
    int quantity = 0;

    Q_INVOKABLE QEloquent::Relation<Sale> sale() const;
    Q_INVOKABLE QEloquent::Relation<Product> product() const;
};

// ========= Smart Models =========

class SmartProduct : public QEloquent::SmartModel
{
    Q_GADGET
    Q_PROPERTY(QEloquent::Data<QString> name MEMBER name USER true)
    Q_PROPERTY(QString description MEMBER description)
    Q_PROPERTY(double price MEMBER price)
    Q_PROPERTY(QString barcode MEMBER barcode)
    // categoryId: int (dynamic)

    Q_CLASSINFO("orm:table", "Products")
    Q_CLASSINFO("orm:foreign", "productId")
    Q_CLASSINFO("orm:hidden", "categoryId")
    Q_CLASSINFO("orm:append", "since")

    QELOQUENT_MODEL(SmartProduct)

public:
    SmartProduct() : QEloquent::SmartModel(IntegerID) { }

    QEloquent::Data<QString> name;
    QString description;
    double price = 0.0;
    QString barcode;
};

class SmartTestModel : public QEloquent::SmartModel
{
    Q_GADGET
    Q_PROPERTY(QEloquent::Timestamp testedAt MEMBER testedAt)
    Q_CLASSINFO("orm:table", "Products")
    Q_CLASSINFO("orm:generated", "testedAt")

    QELOQUENT_MODEL(SmartTestModel)

public:
    SmartTestModel() : QEloquent::SmartModel(UuidID) {}

    QEloquent::Timestamp testedAt;
};

#endif // COMPLEX_MODELS_H
