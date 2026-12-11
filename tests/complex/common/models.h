#ifndef COMPLEX_MODELS_H
#define COMPLEX_MODELS_H

#include <qeltest/simple/models.h>

#include <QEloquent/relation.h>

class Stock;
class Category;
class SaleItem;
class UserGroup;

class Product : public SimpleProduct, public QEloquent::ModelHelpers<Product>
{
    Q_GADGET
    Q_CLASSINFO("orm:with+", "stock")
    Q_CLASSINFO("orm:append+", "fullDescription, priced")
    QELOQUENT_MODEL_HELPERS(Product)

public:
    Product();

    Q_INVOKABLE QString fullDescription() const;
    Q_INVOKABLE QString priced() const;

    Q_INVOKABLE QEloquent::Relation<Stock> stock() const;
    Q_INVOKABLE QEloquent::Relation<Category> category() const;
};

class Stock : public SimpleStock, public QEloquent::ModelHelpers<Stock>
{
    Q_GADGET
    QELOQUENT_MODEL_HELPERS(Stock)

public:
    Stock();

    Q_INVOKABLE QEloquent::Relation<Product> product() const;
};

class Category : public SimpleCategory, public QEloquent::ModelHelpers<Category>
{
    Q_GADGET
    Q_CLASSINFO("orm:append+", "productCount")
    QELOQUENT_MODEL_HELPERS(Category)

public:
    Category();

    Q_INVOKABLE int productCount() const;
    Q_INVOKABLE QEloquent::Relation<Product> products() const;
    Q_INVOKABLE QEloquent::Relation<SaleItem> saleItems() const;
};

class User : public QEloquent::Model, public QEloquent::ModelHelpers<User>
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString email MEMBER email)
    Q_PROPERTY(QString password MEMBER password)

    Q_CLASSINFO("table", "Users")
    Q_CLASSINFO("hidden", "password")

public:
    User();

    int id = 0;
    QString name;
    QString email;
    QString password;

    Q_INVOKABLE QEloquent::Relation<UserGroup> groups() const;
};

class UserGroup : public QEloquent::Model, public QEloquent::ModelHelpers<UserGroup>
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)

    Q_CLASSINFO("table", "UserGroups")

public:
    UserGroup();

    int id = 0;
    QString name;

    Q_INVOKABLE QEloquent::Relation<User> users() const;
};

class Sale : public QEloquent::Model, public QEloquent::ModelHelpers<Sale>
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(int number MEMBER number)
    Q_PROPERTY(double amount MEMBER amount)

    Q_CLASSINFO("hidden", "sellerId");
    Q_CLASSINFO("table", "Sales")

public:
    Sale();

    int id = 0;
    int number = 0;
    double amount = 0.0;

    Q_INVOKABLE QEloquent::Relation<User> seller() const;
    Q_INVOKABLE QEloquent::Relation<UserGroup> groups() const;
};

class SaleItem : public QEloquent::Model, public QEloquent::ModelHelpers<SaleItem>
{
    Q_GADGET
    Q_PROPERTY(int id MEMBER id)
    Q_PROPERTY(double unitPrice MEMBER unitPrice)
    Q_PROPERTY(int quantity MEMBER quantity)

    Q_CLASSINFO("hidden", "saleId, productId");
    Q_CLASSINFO("table", "SaleItems")

public:
    SaleItem();

    int id = 0;
    double unitPrice = 0.0;
    int quantity = 0;

    Q_INVOKABLE QEloquent::Relation<Sale> sale() const;
    Q_INVOKABLE QEloquent::Relation<Product> product() const;
};

// ========= Smart Models =========

class SmartProduct : public QEloquent::SmartModel, public QEloquent::ModelHelpers<SmartProduct>
{
    Q_GADGET
    Q_PROPERTY(QEloquent::Data<QString> name MEMBER name USER true)
    Q_PROPERTY(QString description MEMBER description)
    Q_PROPERTY(double price MEMBER price)
    Q_PROPERTY(QString barcode MEMBER barcode)
    // categoryId: int (dynamic)

    Q_CLASSINFO("table", "Products")
    Q_CLASSINFO("foreign", "productId")
    Q_CLASSINFO("hidden", "categoryId")
    Q_CLASSINFO("append", "since")

public:
    SmartProduct() : QEloquent::SmartModel(this, IntegerID) { }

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
    Q_CLASSINFO("generated", "testedAt")

public:
    SmartTestModel() : QEloquent::SmartModel(this, UuidID) {}

    QEloquent::Timestamp testedAt;
};

#endif // COMPLEX_MODELS_H
