#ifndef INVOICE_DATA_H
#define INVOICE_DATA_H

#include <string>
#include <vector>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace invoice {

struct Address {
    std::string line1;
    std::string line2;
    std::string city;
    std::string state;
    std::string postal_code;
    std::string country;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Address, line1, line2, city, state, postal_code, country)
};

struct Customer {
    std::string full_name;
    std::string email;
    std::string phone;
    Address address;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Customer, full_name, email, phone, address)
};

struct Item {
    int number;
    std::string book_title;
    std::string author;
    double price;
    int quantity;
    double subtotal;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Item, number, book_title, author, price, quantity, subtotal)
};

struct Totals {
    int items_count;
    double subtotal;
    double vat;
    double shipping;
    double total;
    std::string currency;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Totals, items_count, subtotal, vat, shipping, total, currency)
};

struct InvoiceData {
    std::string order_id;
    std::string invoice_number;
    std::string created_at;
    Customer customer;
    std::vector<Item> items;
    Totals totals;
    std::string payment_method;
    std::string status;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(InvoiceData, order_id, invoice_number, created_at, customer, items, totals, payment_method, status)
};

} // namespace invoice

#endif // INVOICE_DATA_H
