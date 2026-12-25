/*
 * Supermarket Billing System using Structures and Files
 * Course: 26GE005 - Problem Solving Using C
 *
 * Features:
 * 1. Add products
 * 2. Display products
 * 3. Search product by ID
 * 4. Generate customer bill and save bill record
 *
 * Product data is stored in products.dat.
 * Bill summaries are stored in bills.txt.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PRODUCT_FILE "products.dat"
#define BILL_FILE "bills.txt"
#define NAME_SIZE 50
#define MAX_ITEMS 50

typedef struct {
    int id;
    char name[NAME_SIZE];
    float price;
    int quantity;
} Product;

void addProduct(void);
void displayProducts(void);
void searchProduct(void);
void generateBill(void);
int findProduct(int id, Product *result);
void clearInputBuffer(void);

void clearInputBuffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard remaining input */
    }
}

/* Search the product file and copy the matching record into result. */
int findProduct(int id, Product *result) {
    FILE *fp = fopen(PRODUCT_FILE, "rb");
    Product p;

    if (fp == NULL) {
        return 0;
    }

    while (fread(&p, sizeof(Product), 1, fp) == 1) {
        if (p.id == id) {
            if (result != NULL) {
                *result = p;
            }
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* Add a new product after checking its ID and input values. */
void addProduct(void) {
    Product p;
    FILE *fp;

    printf("\nEnter product ID: ");
    if (scanf("%d", &p.id) != 1 || p.id <= 0) {
        printf("Invalid product ID.\n");
        clearInputBuffer();
        return;
    }

    if (findProduct(p.id, NULL)) {
        printf("Product ID already exists.\n");
        return;
    }

    printf("Enter product name (single word): ");
    if (scanf("%49s", p.name) != 1) {
        printf("Invalid product name.\n");
        clearInputBuffer();
        return;
    }

    printf("Enter price: ");
    if (scanf("%f", &p.price) != 1 || p.price <= 0) {
        printf("Price must be greater than zero.\n");
        clearInputBuffer();
        return;
    }

    printf("Enter available quantity: ");
    if (scanf("%d", &p.quantity) != 1 || p.quantity < 0) {
        printf("Quantity cannot be negative.\n");
        clearInputBuffer();
        return;
    }

    fp = fopen(PRODUCT_FILE, "ab");
    if (fp == NULL) {
        printf("Unable to open product file.\n");
        return;
    }

    if (fwrite(&p, sizeof(Product), 1, fp) == 1) {
        printf("Product added successfully.\n");
    } else {
        printf("Error while saving product.\n");
    }
    fclose(fp);
}

/* Display all products stored in the binary file. */
void displayProducts(void) {
    FILE *fp = fopen(PRODUCT_FILE, "rb");
    Product p;
    int count = 0;

    if (fp == NULL) {
        printf("\nNo products found. Add products first.\n");
        return;
    }

    printf("\n---------------- PRODUCT LIST ----------------\n");
    printf("%-8s %-20s %-12s %-10s\n",
           "ID", "Name", "Price", "Quantity");
    printf("------------------------------------------------\n");

    while (fread(&p, sizeof(Product), 1, fp) == 1) {
        printf("%-8d %-20s Rs.%-9.2f %-10d\n",
               p.id, p.name, p.price, p.quantity);
        count++;
    }

    printf("------------------------------------------------\n");
    printf("Total products: %d\n", count);
    fclose(fp);
}

/* Search for and display one product using its ID. */
void searchProduct(void) {
    int id;
    Product p;

    printf("\nEnter product ID to search: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID.\n");
        clearInputBuffer();
        return;
    }

    if (findProduct(id, &p)) {
        printf("\nProduct found\n");
        printf("ID       : %d\n", p.id);
        printf("Name     : %s\n", p.name);
        printf("Price    : Rs. %.2f\n", p.price);
        printf("Quantity : %d\n", p.quantity);
    } else {
        printf("Product with ID %d not found.\n", id);
    }
}

/*
 * Generate a bill. Each purchased item is checked against the stored stock.
 * Updated stock is written to a temporary file and then replaces the old file.
 */
void generateBill(void) {
    int ids[MAX_ITEMS], quantities[MAX_ITEMS];
    int n, i, j, valid = 1;
    Product p;
    float subtotal = 0.0f, discount, netTotal;
    FILE *fp, *temp, *bill;
    char customer[NAME_SIZE];

    printf("\nEnter customer name (single word): ");
    if (scanf("%49s", customer) != 1) {
        printf("Invalid customer name.\n");
        clearInputBuffer();
        return;
    }

    printf("Enter number of different products (1-%d): ", MAX_ITEMS);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX_ITEMS) {
        printf("Invalid number of products.\n");
        clearInputBuffer();
        return;
    }

    for (i = 0; i < n; i++) {
        printf("Enter product ID and quantity for item %d: ", i + 1);
        if (scanf("%d %d", &ids[i], &quantities[i]) != 2 ||
            quantities[i] <= 0) {
            printf("Invalid item details.\n");
            clearInputBuffer();
            return;
        }

        if (!findProduct(ids[i], &p)) {
            printf("Product ID %d does not exist. Bill cancelled.\n", ids[i]);
            return;
        }
        if (quantities[i] > p.quantity) {
            printf("Insufficient stock for product ID %d. Bill cancelled.\n",
                   ids[i]);
            return;
        }

        /* Prevent duplicate product IDs in one bill for simpler stock update. */
        for (j = 0; j < i; j++) {
            if (ids[j] == ids[i]) {
                printf("Enter each product ID only once per bill.\n");
                return;
            }
        }
    }

    /* Calculate subtotal using the current product prices. */
    for (i = 0; i < n; i++) {
        if (!findProduct(ids[i], &p)) {
            valid = 0;
            break;
        }
        subtotal += p.price * quantities[i];
    }
    if (!valid) {
        printf("Unable to read product details. Bill cancelled.\n");
        return;
    }

    /* Example project rule: 5 percent discount for bills of Rs. 1000 or more. */
    discount = (subtotal >= 1000.0f) ? subtotal * 0.05f : 0.0f;
    netTotal = subtotal - discount;

    /* Update product quantities in a temporary file. */
    fp = fopen(PRODUCT_FILE, "rb");
    if (fp == NULL) {
        printf("Unable to open product file.\n");
        return;
    }

    temp = fopen("products.tmp", "wb");
    if (temp == NULL) {
        fclose(fp);
        printf("Unable to create temporary file.\n");
        return;
    }

    while (fread(&p, sizeof(Product), 1, fp) == 1) {
        for (i = 0; i < n; i++) {
            if (p.id == ids[i]) {
                p.quantity -= quantities[i];
            }
        }
        if (fwrite(&p, sizeof(Product), 1, temp) != 1) {
            valid = 0;
            break;
        }
    }
    fclose(fp);
    fclose(temp);

    if (!valid) {
        remove("products.tmp");
        printf("Stock update failed. Bill not saved.\n");
        return;
    }

    if (remove(PRODUCT_FILE) != 0 || rename("products.tmp", PRODUCT_FILE) != 0) {
        printf("Could not update product file. Check file permissions.\n");
        return;
    }

    /* Save a permanent summary of the bill. */
    bill = fopen(BILL_FILE, "a");
    if (bill == NULL) {
        printf("Warning: bill file could not be opened.\n");
    } else {
        fprintf(bill, "Customer: %s | Subtotal: Rs. %.2f | Discount: Rs. %.2f"
                      " | Net: Rs. %.2f\n",
                customer, subtotal, discount, netTotal);
        fclose(bill);
    }

    printf("\n=============== CUSTOMER BILL ===============\n");
    printf("Customer: %s\n", customer);
    printf("%-8s %-15s %-8s %-10s\n",
           "ID", "Product", "Qty", "Amount");
    printf("----------------------------------------------\n");

    for (i = 0; i < n; i++) {
        if (findProduct(ids[i], &p)) {
            /* Product quantity is updated, but price and name remain unchanged. */
            printf("%-8d %-15s %-8d Rs.%-8.2f\n",
                   p.id, p.name, quantities[i], p.price * quantities[i]);
        }
    }

    printf("----------------------------------------------\n");
    printf("Subtotal : Rs. %.2f\n", subtotal);
    printf("Discount : Rs. %.2f\n", discount);
    printf("Net Total: Rs. %.2f\n", netTotal);
    printf("Thank you for shopping!\n");
}

int main(void) {
    int choice;

    do {
        printf("\n========== SUPERMARKET BILLING SYSTEM ==========\n");
        printf("1. Add product\n");
        printf("2. Display all products\n");
        printf("3. Search product\n");
        printf("4. Generate customer bill\n");
        printf("5. Exit\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Exiting program.\n");
            clearInputBuffer();
            break;
        }

        switch (choice) {
            case 1: addProduct(); break;
            case 2: displayProducts(); break;
            case 3: searchProduct(); break;
            case 4: generateBill(); break;
            case 5: printf("Thank you. Program closed.\n"); break;
            default: printf("Invalid choice. Try again.\n");
        }
    } while (choice != 5);

    return 0;
}
