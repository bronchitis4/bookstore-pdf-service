#include <iostream>
#include <string>
#include <sstream>
#include <httplib.h>
#include <nlohmann/json.hpp>
#include "models/invoice_data.h"

using json = nlohmann::json;
using namespace invoice;

// Error response helper
void sendError(httplib::Response& res, int status, const std::string& message) {
    json error_json = {
        {"error", message}
    };
    res.set_content(error_json.dump(), "application/json");
    res.status = status;
}

// Enhanced PDF generation with all invoice data
std::string generateMockPDF(const InvoiceData& data) {
    std::stringstream content;
    
    // Build PDF content stream
    content << "BT\n";
    content << "/F1 18 Tf\n";
    content << "50 750 Td\n";
    content << "(BOOKSTORE - Invoice) Tj\n";
    
    content << "0 -25 Td\n";
    content << "/F1 12 Tf\n";
    content << "(Invoice Number: " << data.invoice_number << ") Tj\n";
    
    content << "0 -15 Td\n";
    content << "(Date: " << data.created_at.substr(0, 10) << ") Tj\n";
    
    content << "0 -30 Td\n";
    content << "/F1 14 Tf\n";
    content << "(Customer Information) Tj\n";
    
    content << "0 -20 Td\n";
    content << "/F1 10 Tf\n";
    content << "(Name: " << data.customer.full_name << ") Tj\n";
    
    content << "0 -12 Td\n";
    content << "(Email: " << data.customer.email << ") Tj\n";
    
    content << "0 -12 Td\n";
    content << "(Phone: " << data.customer.phone << ") Tj\n";
    
    content << "0 -12 Td\n";
    content << "(Address: " << data.customer.address.line1 << ") Tj\n";
    
    if (!data.customer.address.line2.empty()) {
        content << "0 -12 Td\n";
        content << "(" << data.customer.address.line2 << ") Tj\n";
    }
    
    content << "0 -12 Td\n";
    content << "(" << data.customer.address.city << ", " << data.customer.address.state << " " 
            << data.customer.address.postal_code << ") Tj\n";
    
    content << "0 -12 Td\n";
    content << "(" << data.customer.address.country << ") Tj\n";
    
    content << "0 -30 Td\n";
    content << "/F1 14 Tf\n";
    content << "(Items) Tj\n";
    
    content << "0 -20 Td\n";
    content << "/F1 10 Tf\n";
    
    // Items
    for (const auto& item : data.items) {
        content << "0 -15 Td\n";
        content << "(" << item.number << ". " << item.book_title << " - " << item.author << ") Tj\n";
        content << "0 -12 Td\n";
        content << "(   Qty: " << item.quantity << " x " << item.price << " UAH = " 
                << item.subtotal << " UAH) Tj\n";
    }
    
    content << "0 -30 Td\n";
    content << "/F1 14 Tf\n";
    content << "(Totals) Tj\n";
    
    content << "0 -20 Td\n";
    content << "/F1 10 Tf\n";
    content << "(Items: " << data.totals.items_count << ") Tj\n";
    
    content << "0 -12 Td\n";
    content << "(Subtotal: " << data.totals.subtotal << " " << data.totals.currency << ") Tj\n";
    
    content << "0 -12 Td\n";
    content << "(VAT \\(20%\\): " << data.totals.vat << " " << data.totals.currency << ") Tj\n";
    
    content << "0 -12 Td\n";
    content << "(Shipping: " << data.totals.shipping << " " << data.totals.currency << ") Tj\n";
    
    content << "0 -15 Td\n";
    content << "/F1 14 Tf\n";
    content << "(TOTAL: " << data.totals.total << " " << data.totals.currency << ") Tj\n";
    
    content << "ET\n";
    
    std::string streamContent = content.str();
    int streamLength = streamContent.length();
    
    // Build complete PDF
    std::string pdf = "%PDF-1.4\n";
    pdf += "1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n";
    pdf += "2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n";
    pdf += "3 0 obj\n<< /Type /Page /Parent 2 0 R /Resources 4 0 R /MediaBox [0 0 612 792] /Contents 5 0 R >>\nendobj\n";
    pdf += "4 0 obj\n<< /Font << /F1 << /Type /Font /Subtype /Type1 /BaseFont /Helvetica >> >> >>\nendobj\n";
    pdf += "5 0 obj\n<< /Length " + std::to_string(streamLength) + " >>\nstream\n";
    pdf += streamContent;
    pdf += "endstream\nendobj\n";
    pdf += "xref\n0 6\n0000000000 65535 f\n0000000009 00000 n\n0000000058 00000 n\n0000000115 00000 n\n";
    pdf += "0000000214 00000 n\n0000000304 00000 n\ntrailer\n<< /Size 6 /Root 1 0 R >>\nstartxref\n";
    pdf += std::to_string(pdf.length()) + "\n%%EOF\n";
    
    return pdf;
}

// Main invoice generation endpoint
void handleGenerateInvoice(const httplib::Request& req, httplib::Response& res) {
    try {
        // Parse JSON request
        json request_json;
        try {
            request_json = json::parse(req.body);
        } catch (const json::parse_error& e) {
            std::cerr << "JSON parse error: " << e.what() << std::endl;
            sendError(res, 400, "Invalid JSON");
            return;
        }
        
        // Validate required fields
        const std::vector<std::string> required_fields = {
            "order_id", "invoice_number", "created_at", "customer", 
            "items", "totals", "payment_method", "status"
        };
        
        for (const auto& field : required_fields) {
            if (!request_json.contains(field)) {
                std::cerr << "Missing required field: " << field << std::endl;
                sendError(res, 400, "Missing required field: " + field);
                return;
            }
        }
        
        // Deserialize to InvoiceData
        InvoiceData invoice_data;
        try {
            invoice_data = request_json.get<InvoiceData>();
        } catch (const json::exception& e) {
            std::cerr << "JSON deserialization error: " << e.what() << std::endl;
            sendError(res, 400, "Invalid request data structure");
            return;
        }
        
        // Log request
        std::cout << "Generating invoice for order: " << invoice_data.order_id << std::endl;
        std::cout << "Customer: " << invoice_data.customer.full_name << std::endl;
        std::cout << "Items count: " << invoice_data.items.size() << std::endl;
        
        // Generate mock PDF (replace with real PDF generation when libharu is available)
        std::string pdf_data = generateMockPDF(invoice_data);
        
        // Send PDF response
        res.set_content(pdf_data, "application/pdf");
        res.set_header("Content-Disposition", 
            "attachment; filename=\"invoice-" + invoice_data.order_id + ".pdf\"");
        res.status = 200;
        
        std::cout << "Invoice generated successfully. Size: " << pdf_data.size() << " bytes" << std::endl;
        std::cout << "NOTE: Using mock PDF generator. Install libharu for full PDF generation." << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << std::endl;
        sendError(res, 500, "Internal server error");
    }
}

// Health check endpoint
void handleHealthCheck(const httplib::Request& req, httplib::Response& res) {
    json health_json = {
        {"status", "healthy"},
        {"service", "PDF Invoice Generator (Mock Mode)"},
        {"version", "1.0.0"},
        {"note", "Using mock PDF generator. Install libharu for full features."}
    };
    res.set_content(health_json.dump(), "application/json");
    res.status = 200;
}

int main() {
    httplib::Server server;
    
    // Configure server
    server.set_read_timeout(30);   // 30 seconds
    server.set_write_timeout(30);
    
    // Request size limit: 1MB
    server.set_payload_max_length(1024 * 1024);
    
    // Routes
    server.Post("/api/generate-invoice", handleGenerateInvoice);
    server.Get("/health", handleHealthCheck);
    
    // Root endpoint
    server.Get("/", [](const httplib::Request& req, httplib::Response& res) {
        json info = {
            {"service", "PDF Invoice Generator"},
            {"version", "1.0.0 (Mock Mode)"},
            {"note", "Using mock PDF generator. Install libharu for full features."},
            {"endpoints", {
                {{"method", "POST"}, {"path", "/api/generate-invoice"}, {"description", "Generate PDF invoice"}},
                {{"method", "GET"}, {"path", "/health"}, {"description", "Health check"}}
            }}
        };
        res.set_content(info.dump(2), "application/json");
    });
    
    // Error handler
    server.set_error_handler([](const httplib::Request& req, httplib::Response& res) {
        json error_json = {
            {"error", "Not found"},
            {"path", req.path}
        };
        res.set_content(error_json.dump(), "application/json");
    });
    
    // Start server
    const char* host = "localhost";
    int port = 8001;
    
    std::cout << "========================================" << std::endl;
    std::cout << "  PDF Invoice Service (Mock Mode)" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "NOTE: Using mock PDF generator" << std::endl;
    std::cout << "Install libharu for full PDF features" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Listening on http://" << host << ":" << port << std::endl;
    std::cout << "Endpoints:" << std::endl;
    std::cout << "  POST /api/generate-invoice" << std::endl;
    std::cout << "  GET  /health" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Press Ctrl+C to stop" << std::endl;
    std::cout << std::endl;
    
    if (!server.listen(host, port)) {
        std::cerr << "Failed to start server on " << host << ":" << port << std::endl;
        return 1;
    }
    
    return 0;
}
