#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ITEMS 50
#define NAME_LEN 50
#define PHONE_LEN 20
#define ADDR_LEN 100
#define ITEM_LEN 31

typedef struct {
    int day;
    int month;
    int year;
} Date;

typedef struct {
    char name[NAME_LEN];
    char phone[PHONE_LEN];
    char address[ADDR_LEN];
} Customer;

typedef struct {
    char itemName[ITEM_LEN];
    int quantity;
    double unitPrice;
    double lineTotal;
} LineItem;

typedef struct {
    int orderId;
    Date date;
    Customer customer;
    LineItem items[MAX_ITEMS];
    int itemCount;
    double taxRate;
    double subtotal;
    double tax;
    double grandTotal;
} Order;

void readLine(const char *prompt, char *buffer, size_t size)
{
    int ch;
    size_t length;

    for (;;) {
        printf("%s", prompt);
        if (fgets(buffer, (int)size, stdin) == NULL) {
            printf("\nInput ended unexpectedly.\n");
            exit(EXIT_FAILURE);
        }
        length = strcspn(buffer, "\n");
        if (buffer[length] == '\n') {
            buffer[length] = '\0';
        } else {
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
        }
        if (strspn(buffer, " \t\r") != strlen(buffer)) {
            return;
        }
        printf("This field cannot be empty.\n");
    }
}

int isBlank(const char *text)
{
    while (isspace((unsigned char)*text)) {
        text++;
    }
    return *text == '\0';
}

int readInt(const char *prompt, int min, int max)
{
    char buffer[64];
    char *end;
    long value;

    for (;;) {
        readLine(prompt, buffer, sizeof buffer);
        value = strtol(buffer, &end, 10);
        if (end != buffer && isBlank(end) && value >= min && value <= max) {
            return (int)value;
        }
        printf("Enter a whole number from %d to %d.\n", min, max);
    }
}

double readDouble(const char *prompt, double min, double max)
{
    char buffer[64];
    char *end;
    double value;

    for (;;) {
        readLine(prompt, buffer, sizeof buffer);
        value = strtod(buffer, &end);
        if (end != buffer && isBlank(end) && value >= min && value <= max) {
            return value;
        }
        printf("Enter a number from %.2f to %.2f.\n", min, max);
    }
}

int daysInMonth(int month, int year)
{
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;

    return (month == 2 && leap) ? 29 : days[month - 1];
}

void readOrder(Order *order)
{
    int i;
    LineItem *item;

    order->orderId = readInt("Order ID: ", 1, 999999999);

    printf("\nOrder Date\n");
    order->date.year = readInt("Year: ", 1900, 2100);
    order->date.month = readInt("Month: ", 1, 12);
    order->date.day = readInt("Day: ", 1, daysInMonth(order->date.month, order->date.year));

    printf("\nCustomer Information\n");
    readLine("Name: ", order->customer.name, sizeof order->customer.name);
    readLine("Phone: ", order->customer.phone, sizeof order->customer.phone);
    readLine("Address: ", order->customer.address, sizeof order->customer.address);

    printf("\n");
    order->itemCount = readInt("Number of items: ", 1, MAX_ITEMS);

    for (i = 0; i < order->itemCount; i++) {
        item = &order->items[i];
        printf("\nItem %d\n", i + 1);
        readLine("Item name: ", item->itemName, sizeof item->itemName);
        item->quantity = readInt("Quantity: ", 1, 10000);
        item->unitPrice = readDouble("Unit price: ", 0.01, 1000000.0);
    }

    printf("\n");
    order->taxRate = readDouble("Tax rate (%): ", 0.0, 100.0);
}

void computeTotals(Order *order)
{
    LineItem *item;

    order->subtotal = 0.0;
    for (item = order->items; item < order->items + order->itemCount; item++) {
        item->lineTotal = item->quantity * item->unitPrice;
        order->subtotal += item->lineTotal;
    }
    order->tax = order->subtotal * order->taxRate / 100.0;
    order->grandTotal = order->subtotal + order->tax;
}

void printInvoice(FILE *out, const Order *order)
{
    int i;
    const LineItem *item;
    const char *thick = "============================================================================";
    const char *thin = "----------------------------------------------------------------------------";

    fprintf(out, "%s\n", thick);
    fprintf(out, "%42s\n", "INVOICE");
    fprintf(out, "%s\n", thick);
    fprintf(out, "Order ID : %d\n", order->orderId);
    fprintf(out, "Date     : %02d-%02d-%04d\n", order->date.day, order->date.month, order->date.year);
    fprintf(out, "Customer : %s\n", order->customer.name);
    fprintf(out, "Phone    : %s\n", order->customer.phone);
    fprintf(out, "Address  : %s\n", order->customer.address);
    fprintf(out, "%s\n", thin);
    fprintf(out, "%-4s %-30s %6s %14s %18s\n", "No.", "Item", "Qty", "Unit Price", "Line Total");
    fprintf(out, "%s\n", thin);

    for (i = 0; i < order->itemCount; i++) {
        item = order->items + i;
        fprintf(out, "%-4d %-30s %6d %14.2f %18.2f\n",
                i + 1, item->itemName, item->quantity, item->unitPrice, item->lineTotal);
    }

    fprintf(out, "%s\n", thin);
    fprintf(out, "%-57s %18.2f\n", "Subtotal", order->subtotal);
    fprintf(out, "Tax (%6.2f%%)%44s %18.2f\n", order->taxRate, "", order->tax);
    fprintf(out, "%-57s %18.2f\n", "Grand Total", order->grandTotal);
    fprintf(out, "%s\n", thick);
}

int exportInvoice(const Order *order)
{
    char fileName[40];
    FILE *file;
    int failed;

    snprintf(fileName, sizeof fileName, "invoice_%d.txt", order->orderId);
    file = fopen(fileName, "w");
    if (file == NULL) {
        perror("Could not create invoice file");
        return 0;
    }

    printInvoice(file, order);
    failed = ferror(file);
    if (fclose(file) != 0 || failed) {
        printf("Error while writing the invoice file.\n");
        return 0;
    }

    printf("\nInvoice exported to %s\n", fileName);
    return 1;
}

int main(void)
{
    static Order order;
    Order *orderPtr = &order;

    printf("===== Order & Line-Item Invoice System =====\n\n");
    readOrder(orderPtr);
    computeTotals(orderPtr);
    printf("\n");
    printInvoice(stdout, orderPtr);

    return exportInvoice(orderPtr) ? EXIT_SUCCESS : EXIT_FAILURE;
}
