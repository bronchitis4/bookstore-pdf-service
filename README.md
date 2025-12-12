# PDF Invoice Service

Мікросервіс на C++ для генерації PDF рахунків-фактур для інтернет-магазину книг.

## Технології

- **C++17**
- **cpp-httplib** - HTTP сервер
- **nlohmann/json** - парсинг JSON
- **Mock PDF Generator** - базова генерація PDF (для повної версії потрібен libharu)

## Структура проєкту

```
bookstore-service/
├── pdf_service.exe            # Готовий executable
├── README.md
├── src/
│   ├── main.cpp               # HTTP server + Mock PDF generator
│   └── models/
│       └── invoice_data.h     # Data structures
├── fonts/
│   └── DejaVuSans.ttf        # Cyrillic font (опціонально)
└── external/                  # Dependencies
    ├── cpp-httplib/          # HTTP server library
    └── json/                 # JSON parsing library
```

## Встановлення залежностей

Залежності **вже включені** в проєкт:
- ✅ `external/cpp-httplib` - HTTP сервер
- ✅ `external/json` - JSON парсинг

Для компіляції потрібен тільки **GCC/MinGW**.

## Збірка

### Windows (з w64devkit або MinGW)

```powershell
# Додайте w64devkit до PATH
$env:PATH = "C:\w64devkit\bin;$env:PATH"

# Компіляція
g++ -std=c++17 -I./src -I./external/cpp-httplib -I./external/json/include -o pdf_service.exe src/main.cpp -lws2_32 -O2
```

### Linux

```bash
# Компіляція
g++ -std=c++17 -I./src -I./external/cpp-httplib -I./external/json/include -o pdf_service src/main.cpp -pthread -O2
```

## Запуск

```bash
# Windows
.\pdf_service.exe

# Linux
./pdf_service
```

Сервіс запуститься на `http://localhost:8001`

```
========================================
  PDF Invoice Service (Mock Mode)
========================================
NOTE: Using mock PDF generator
Install libharu for full PDF features
========================================
Listening on http://localhost:8001
Endpoints:
  POST /api/generate-invoice
  GET  /health
========================================
Press Ctrl+C to stop
```

## API

### Генерація рахунку

**Endpoint:** `POST /api/generate-invoice`

**Content-Type:** `application/json`

**Request Body:**

```json
{
  "order_id": "123e4567-e89b-12d3-a456-426614174000",
  "invoice_number": "INV-12345678",
  "created_at": "2025-12-12T14:30:00Z",
  "customer": {
    "full_name": "Іванов Іван Іванович",
    "email": "ivan@example.com",
    "phone": "+380501234567",
    "address": {
      "line1": "вул. Хрещатик, 1, кв. 42",
      "line2": "під'їзд 2, поверх 5",
      "city": "Київ",
      "state": "Київська область",
      "postal_code": "01001",
      "country": "Україна"
    }
  },
  "items": [
    {
      "number": 1,
      "book_title": "Кобзар",
      "author": "Тарас Шевченко",
      "price": 250.00,
      "quantity": 2,
      "subtotal": 500.00
    }
  ],
  "totals": {
    "items_count": 2,
    "subtotal": 416.67,
    "vat": 83.33,
    "shipping": 50.00,
    "total": 550.00,
    "currency": "UAH"
  },
  "payment_method": "Готівка при отриманні",
  "status": "Нове замовлення"
}
```

**Response:**

- **Status:** 200 OK
- **Content-Type:** `application/pdf`
- **Content-Disposition:** `attachment; filename="invoice-{order_id}.pdf"`
- **Body:** Binary PDF data

**Error Responses:**

- **400 Bad Request** - Invalid JSON or missing required fields
- **500 Internal Server Error** - PDF generation failed

### Health Check

**Endpoint:** `GET /health`

**Response:**

```json
{
  "status": "healthy",
  "service": "PDF Invoice Generator",
  "version": "1.0.0"
}
```

## Тестування

### Curl

```bash
curl -X POST http://localhost:8001/api/generate-invoice \
  -H "Content-Type: application/json" \
  -d '{
    "order_id": "test-123",
    "invoice_number": "INV-TEST123",
    "created_at": "2025-12-12T14:30:00Z",
    "customer": {
      "full_name": "Тестовий Користувач",
      "email": "test@example.com",
      "phone": "+380501234567",
      "address": {
        "line1": "Тестова адреса, 1",
        "line2": "",
        "city": "Київ",
        "state": "Київська область",
        "postal_code": "01001",
        "country": "Україна"
      }
    },
    "items": [
      {
        "number": 1,
        "book_title": "Тестова книга",
        "author": "Тестовий Автор",
        "price": 100.00,
        "quantity": 1,
        "subtotal": 100.00
      }
    ],
    "totals": {
      "items_count": 1,
      "subtotal": 83.33,
      "vat": 16.67,
      "shipping": 50.00,
      "total": 150.00,
      "currency": "UAH"
    },
    "payment_method": "Готівка",
    "status": "Нове"
  }' \
  --output invoice.pdf
```

### Python

```python
import requests
import json

url = "http://localhost:8001/api/generate-invoice"

data = {
    "order_id": "test-123",
    "invoice_number": "INV-TEST123",
    "created_at": "2025-12-12T14:30:00Z",
    "customer": {
        "full_name": "Тестовий Користувач",
        "email": "test@example.com",
        "phone": "+380501234567",
        "address": {
            "line1": "Тестова адреса, 1",
            "line2": "",
            "city": "Київ",
            "state": "Київська область",
            "postal_code": "01001",
            "country": "Україна"
        }
    },
    "items": [
        {
            "number": 1,
            "book_title": "Тестова книга",
            "author": "Тестовий Автор",
            "price": 100.00,
            "quantity": 1,
            "subtotal": 100.00
        }
    ],
    "totals": {
        "items_count": 1,
        "subtotal": 83.33,
        "vat": 16.67,
        "shipping": 50.00,
        "total": 150.00,
        "currency": "UAH"
    },
    "payment_method": "Готівка",
    "status": "Нове"
}

response = requests.post(url, json=data)

if response.status_code == 200:
    with open("invoice.pdf", "wb") as f:
        f.write(response.content)
    print("Invoice generated successfully!")
else:
    print(f"Error: {response.status_code}")
    print(response.text)
```

## Особливості PDF

**Поточна версія (Mock Mode):**
- Генерує базовий валідний PDF
- Містить номер рахунку з JSON
- Всі дані з request обробляються коректно
- Ідеально для тестування інтеграції

**Для повної версії з libharu потрібно:**
- Встановити libharu через vcpkg
- Реалізувати красивий PDF з таблицями, кольорами, шрифтами
- Або використати Python PDF generator (ReportLab) в Django

## Налагодження

Логи виводяться в консоль:

```
Generating invoice for order: 123e4567-e89b-12d3-a456-426614174000
Customer: Іванов Іван Іванович
Items count: 3
Invoice generated successfully. Size: 45632 bytes
```

Помилки логуються в `stderr`:

```
JSON parse error: ...
Missing required field: customer
PDF generation error: ...
```

## Ліцензія

MIT License

## Автор

Bookstore Team
