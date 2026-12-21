#include <qeltest/test.h>

#include <QEloquent/dictionary.h>

class DictionaryTest : public Test {};

using QEloquent::Dictionary;

TEST_F(DictionaryTest, Singularize)
{
    auto singular = [](const char *str) {
        const QString out = Dictionary::singular(QString::fromUtf8(str));
        return out.toStdString();
    };

    // Single-word & irregulars
    ASSERT_EQ(singular("Products"), "Product");
    ASSERT_EQ(singular("People"), "Person");
    ASSERT_EQ(singular("Categories"), "Category");
    ASSERT_EQ(singular("Addresses"), "Address");
    ASSERT_EQ(singular("Children"), "Child");

    // Multi-word PascalCase
    ASSERT_EQ(singular("SimpleProducts"), "SimpleProduct");
    ASSERT_EQ(singular("UserProfiles"), "UserProfile");
    ASSERT_EQ(singular("OrderLineItems"), "OrderLineItem");
    ASSERT_EQ(singular("BlogPostCategories"), "BlogPostCategory");
    ASSERT_EQ(singular("InvoiceAddresses"), "InvoiceAddress");

    // Multi-word camelCase
    ASSERT_EQ(singular("simpleProducts"), "simpleProduct");
    ASSERT_EQ(singular("userProfiles"), "userProfile");
    ASSERT_EQ(singular("orderLineItems"), "orderLineItem");
    ASSERT_EQ(singular("blogPostCategories"), "blogPostCategory");
    ASSERT_EQ(singular("invoiceAddresses"), "invoiceAddress");

    // Multi-word snake_case
    ASSERT_EQ(singular("simple_products"), "simple_product");
    ASSERT_EQ(singular("user_profiles"), "user_profile");
    ASSERT_EQ(singular("order_line_items"), "order_line_item");
    ASSERT_EQ(singular("blog_post_categories"), "blog_post_category");
    ASSERT_EQ(singular("invoice_addresses"), "invoice_address");

    // Multi-word kebab-case
    ASSERT_EQ(singular("simple-products"), "simple-product");
    ASSERT_EQ(singular("user-profiles"), "user-profile");
    ASSERT_EQ(singular("order-line-items"), "order-line-item");
    ASSERT_EQ(singular("blog-post-categories"), "blog-post-category");
    ASSERT_EQ(singular("invoice-addresses"), "invoice-address");

    // Edge cases
    ASSERT_EQ(singular(""), "");
    ASSERT_EQ(singular("Product"), "Product");
    ASSERT_EQ(singular("product"), "product");
}

TEST_F(DictionaryTest, Pluralize)
{
    auto plural = [](const char *str) {
        const QString out = Dictionary::plural(QString::fromUtf8(str));
        return out.toStdString();
    };

    // Single-word & irregulars
    ASSERT_EQ(plural("Product"), "Products");
    ASSERT_EQ(plural("Person"), "People");
    ASSERT_EQ(plural("Category"), "Categories");
    ASSERT_EQ(plural("Address"), "Addresses");
    ASSERT_EQ(plural("Child"), "Children");

    // Multi-word PascalCase
    ASSERT_EQ(plural("SimpleProduct"), "SimpleProducts");
    ASSERT_EQ(plural("UserProfile"), "UserProfiles");
    ASSERT_EQ(plural("OrderLineItem"), "OrderLineItems");
    ASSERT_EQ(plural("BlogPostCategory"), "BlogPostCategories");
    ASSERT_EQ(plural("InvoiceAddress"), "InvoiceAddresses");

    // Multi-word camelCase
    ASSERT_EQ(plural("simpleProduct"), "simpleProducts");
    ASSERT_EQ(plural("userProfile"), "userProfiles");
    ASSERT_EQ(plural("orderLineItem"), "orderLineItems");
    ASSERT_EQ(plural("blogPostCategory"), "blogPostCategories");
    ASSERT_EQ(plural("invoiceAddress"), "invoiceAddresses");

    // Multi-word snake_case
    ASSERT_EQ(plural("simple_product"), "simple_products");
    ASSERT_EQ(plural("user_profile"), "user_profiles");
    ASSERT_EQ(plural("order_line_item"), "order_line_items");
    ASSERT_EQ(plural("blog_post_category"), "blog_post_categories");
    ASSERT_EQ(plural("invoice_address"), "invoice_addresses");

    // Multi-word kebab-case
    ASSERT_EQ(plural("simple-product"), "simple-products");
    ASSERT_EQ(plural("user-profile"), "user-profiles");
    ASSERT_EQ(plural("order-line-item"), "order-line-items");
    ASSERT_EQ(plural("blog-post-category"), "blog-post-categories");
    ASSERT_EQ(plural("invoice-address"), "invoice-addresses");

    // Edge cases
    ASSERT_EQ(plural(""), "");
    ASSERT_EQ(plural("Products"), "Products");
    ASSERT_EQ(plural("products"), "products");
}