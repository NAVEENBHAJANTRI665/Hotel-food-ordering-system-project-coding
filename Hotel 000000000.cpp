#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_ITEMS 50
#define MAX_ORDERS 100
#define MAX_STRING 50

// --- Structure Definitions ---
typedef struct {
    int item_id;
    char name[MAX_STRING];
    double price;
    char cuisine[MAX_STRING];
    int prep_time; // in minutes
} MenuItem;

typedef struct {
    int item_id;
    int quantity;
} OrderItem;

typedef struct {
    int order_id;
    int room_number;
    OrderItem items[MAX_ITEMS];
    int item_count;
    char status[MAX_STRING]; // "Received", "Preparing", "Served", "Cancelled"
    double total_bill;
} Order;

// --- Global Variables ---
MenuItem menu[MAX_ITEMS];
int menu_count = 0;
Order orders[MAX_ORDERS];
int order_count = 0;

// --- Function Prototypes ---
void load_menu();
void load_orders();
void save_orders();
void display_menu();
void place_order();
void add_to_order();
void cancel_from_order();
void generate_bill();
void kitchen_summary();
void update_status();
int generate_unique_id();
int find_menu_item(int id);
int find_order(int id);

// --- Main Function ---
int main() {
    int choice;
    srand(time(NULL)); // For unique order ID generation

    load_menu();
    load_orders();

    while (1) {
        printf("\n=============================================\n");
        printf("    HOTEL ROOM SERVICE FOOD ORDERING SYSTEM  \n");
        printf("=============================================\n");
        printf("1. Display Multi-Cuisine Menu\n");
        printf("2. Place New Order\n");
        printf("3. Add Items to Existing Order\n");
        printf("4. Cancel Items from Order\n");
        printf("5. Generate Consolidated Room Bill\n");
        printf("6. View Kitchen Order Summary (Pending)\n");
        printf("7. Update Order Status\n");
        printf("8. Exit System\n");
        printf("---------------------------------------------\n");
        printf("Enter your choice (1-8): ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input! Please enter a number.\n");
            while (getchar() != '\n'); // Clear buffer
            continue;
        }

        switch (choice) {
            case 1: display_menu(); break;
            case 2: place_order(); break;
            case 3: add_to_order(); break;
            case 4: cancel_from_order(); break;
            case 5: generate_bill(); break;
            case 6: kitchen_summary(); break;
            case 7: update_status(); break;
            case 8:
                save_orders();
                printf("\nData saved. Exiting system. Have a great day!\n");
                exit(0);
            default: printf("Invalid choice! Please pick an option between 1 and 8.\n");
        }
    }
    return 0;
}

// --- File Handling Functions ---
void load_menu() {
    FILE *fp = fopen("menu.txt", "r");
    if (!fp) {
        // Create a default menu if file doesn't exist
        fp = fopen("menu.txt", "w");
        fprintf(fp, "101,Spring_Rolls,12.50,Appetizer,10\n");
        fprintf(fp, "102,Paneer_Tikka,15.00,Indian,15\n");
        fprintf(fp, "103,Club_Sandwich,10.00,Continental,8\n");
        fprintf(fp, "104,Hakka_Noodles,14.00,Chinese,12\n");
        fprintf(fp, "105,Molten_Lava_Cake,8.50,Dessert,7\n");
        fclose(fp);
        fp = fopen("menu.txt", "r");
    }

    menu_count = 0;
    while (fscanf(fp, "%d,%[^,],%lf,%[^,],%d\n",
           &menu[menu_count].item_id, menu[menu_count].name,
           &menu[menu_count].price, menu[menu_count].cuisine,
           &menu[menu_count].prep_time) == 5) {
        menu_count++;
        if (menu_count >= MAX_ITEMS) break;
    }
    fclose(fp);
}

void load_orders() {
    FILE *fp = fopen("orders.txt", "r");
    if (!fp) return; // No orders file yet, which is fine initially

    order_count = 0;
    while (fscanf(fp, "%d %d %s %lf %d",
           &orders[order_count].order_id, &orders[order_count].room_number,
           orders[order_count].status, &orders[order_count].total_bill,
           &orders[order_count].item_count) == 5) {

        for (int i = 0; i < orders[order_count].item_count; i++) {
            fscanf(fp, " %d %d", &orders[order_count].items[i].item_id, &orders[order_count].items[i].quantity);
        }
        order_count++;
        if (order_count >= MAX_ORDERS) break;
    }
    fclose(fp);
}

void save_orders() {
    FILE *fp = fopen("orders.txt", "w");
    if (!fp) {
        printf("Error: Could not save order data to disk!\n");
        return;
    }

    for (int i = 0; i < order_count; i++) {
        fprintf(fp, "%d %d %s %.2lf %d",
                orders[i].order_id, orders[i].room_number,
                orders[i].status, orders[i].total_bill, orders[i].item_count);
        for (int j = 0; j < orders[i].item_count; j++) {
            fprintf(fp, " %d %d", orders[i].items[j].item_id, orders[i].items[j].quantity);
        }
        fprintf(fp, "\n");
    }
    fclose(fp);
}

// --- Feature Implementation Functions ---
void display_menu() {
    printf("\n--------------------------------------------------------------------------\n");
    printf("%-7s | %-20s | %-10s | %-12s | %-12s\n", "Item ID", "Name", "Price ($)", "Cuisine", "Prep Time");
    printf("--------------------------------------------------------------------------\n");
    for (int i = 0; i < menu_count; i++) {
        // Replacing underscores with spaces cleanly for display
        char clean_name[MAX_STRING];
        strcpy(clean_name, menu[i].name);
        for (int j = 0; clean_name[j]; j++) if (clean_name[j] == '_') clean_name[j] = ' ';

        printf("%-7d | %-20s | %-10.2lf | %-12s | %d mins\n",
               menu[i].item_id, clean_name, menu[i].price, menu[i].cuisine, menu[i].prep_time);
    }
    printf("--------------------------------------------------------------------------\n");
}

void place_order() {
    int room;
    printf("\nEnter Room Number (1-100): ");
    scanf("%d", &room);
    if (room < 1 || room > 100) {
        printf("Error: Invalid Room Number! Must be between 1 and 100.\n");
        return;
    }

    Order new_order;
    new_order.order_id = generate_unique_id();
    new_order.room_number = room;
    new_order.item_count = 0;
    strcpy(new_order.status, "Received");
    new_order.total_bill = 0.0;

    char choice = 'y';
    while (choice == 'y' || choice == 'Y') {
        int id, qty;
        display_menu();
        printf("Enter Item ID to order: ");
        scanf("%d", &id);

        int menu_idx = find_menu_item(id);
        if (menu_idx == -1) {
            printf("Error: Item ID not found in menu!\n");
            continue;
        }

        printf("Enter Quantity: ");
        scanf("%d", &qty);
        if (qty <= 0) {
            printf("Error: Quantity must be greater than 0.\n");
            continue;
        }

        // Check if item already selected in this workspace, if so, accumulate qty
        int found = -0;
        for(int i=0; i<new_order.item_count; i++) {
            if(new_order.items[i].item_id == id) {
                new_order.items[i].quantity += qty;
                found = 1;
                break;
            }
        }

        if(!found) {
            new_order.items[new_order.item_count].item_id = id;
            new_order.items[new_order.item_count].quantity = qty;
            new_order.item_count++;
        }

        new_order.total_bill += menu[menu_idx].price * qty;

        printf("Add another item? (y/n): ");
        scanf(" %c", &choice);
    }

    if (new_order.item_count > 0) {
        orders[order_count++] = new_order;
        save_orders();
        printf("\n? Success: Order placed successfully! Unique Order ID: **%d**\n", new_order.order_id);
    } else {
        printf("\nOrder discarded because no items were added.\n");
    }
}

void add_to_order() {
    int id;
    printf("\nEnter Order ID to modify: ");
    scanf("%d", &id);

    int ord_idx = find_order(id);
    if (ord_idx == -1) {
        printf("Error: Order ID not found!\n");
        return;
    }

    if (strcmp(orders[ord_idx].status, "Served") == 0 || strcmp(orders[ord_idx].status, "Cancelled") == 0) {
        printf("Error: Cannot modify an order that is already %s!\n", orders[ord_idx].status);
        return;
    }

    display_menu();
    int item_id, qty;
    printf("Enter Item ID to add: ");
    scanf("%d", &item_id);

    int menu_idx = find_menu_item(item_id);
    if (menu_idx == -1) {
        printf("Error: Item ID not found!\n");
        return;
    }

    printf("Enter Quantity: ");
    scanf("%d", &qty);
    if (qty <= 0) {
        printf("Error: Quantity must be greater than 0.\n");
        return;
    }

    // Check if item exists in order; update quantity or append new item row
    int found = 0;
    for (int i = 0; i < orders[ord_idx].item_count; i++) {
        if (orders[ord_idx].items[i].item_id == item_id) {
            orders[ord_idx].items[i].quantity += qty;
            found = 1;
            break;
        }
    }

    if (!found) {
        orders[ord_idx].items[orders[ord_idx].item_count].item_id = item_id;
        orders[ord_idx].items[orders[ord_idx].item_count].quantity = qty;
        orders[ord_idx].item_count++;
    }

    orders[ord_idx].total_bill += menu[menu_idx].price * qty;
    save_orders();
    printf("? Success: Item added to Order ID %d.\n", id);
}

void cancel_from_order() {
    int id;
    printf("\nEnter Order ID to modify: ");
    scanf("%d", &id);

    int ord_idx = find_order(id);
    if (ord_idx == -1) {
        printf("Error: Order ID not found!\n");
        return;
    }

    if (strcmp(orders[ord_idx].status, "Preparing") == 0 || strcmp(orders[ord_idx].status, "Served") == 0) {
        printf("Error: Kitchen is already processing/served this order. Cannot cancel.\n");
        return;
    }

    printf("\nItems in this order:\n");
    for (int i = 0; i < orders[ord_idx].item_count; i++) {
        int m_idx = find_menu_item(orders[ord_idx].items[i].item_id);
        printf("- ID: %d | %s (Qty: %d)\n", menu[m_idx].item_id, menu[m_idx].name, orders[ord_idx].items[i].quantity);
    }

    int cancel_id;
    printf("\nEnter Item ID to cancel: ");
    scanf("%d", &cancel_id);

    int item_idx = -1;
    for (int i = 0; i < orders[ord_idx].item_count; i++) {
        if (orders[ord_idx].items[i].item_id == cancel_id) {
            item_idx = i;
            break;
        }
    }

    if (item_idx == -1) {
        printf("Error: Item not found in this order!\n");
        return;
    }

    int menu_idx = find_menu_item(cancel_id);
    orders[ord_idx].total_bill -= menu[menu_idx].price * orders[ord_idx].items[item_idx].quantity;

    // Shift elements left to drop the cancelled array index position
    for (int i = item_idx; i < orders[ord_idx].item_count - 1; i++) {
        orders[ord_idx].items[i] = orders[ord_idx].items[i + 1];
    }
    orders[ord_idx].item_count--;

    if (orders[ord_idx].item_count == 0) {
        strcpy(orders[ord_idx].status, "Cancelled");
    }

    save_orders();
    printf("? Success: Item removed from order.\n");
}

void generate_bill() {
    int room;
    printf("\nEnter Room Number (1-100) to pull consolidated bill: ");
    scanf("%d", &room);

    double grand_total = 0.0;
    int found = 0;

    printf("\n=============================================\n");
    printf("             CONSOLIDATED ROOM BILL          \n");
    printf("  Room Number: %-3d                           \n", room);
    printf("=============================================\n");

    for (int i = 0; i < order_count; i++) {
        if (orders[i].room_number == room && strcmp(orders[i].status, "Cancelled") != 0) {
            found = 1;
            printf("Order ID: %d | Status: %s\n", orders[i].order_id, orders[i].status);
            printf("---------------------------------------------\n");

            for (int j = 0; j < orders[i].item_count; j++) {
                int m_idx = find_menu_item(orders[i].items[j].item_id);
                double item_cost = menu[m_idx].price * orders[i].items[j].quantity;
                printf("  %-18s x%-2  $%6.2lf\n", menu[m_idx].name, orders[i].items[j].quantity, item_cost);
            }
            printf("---------------------------------------------\n");
            grand_total += orders[i].total_bill;
        }
    }

    if (!found) {
        printf("No active or active served orders found for Room %d.\n", room);
    } else {
        printf("GRAND TOTAL CHARGED TO ROOM:       $%.2lf\n", grand_total);
    }
    printf("=============================================\n");
}

void kitchen_summary() {
    printf("\n=========================================================\n");
    printf("                KITCHEN ORDER SUMMARY (PENDING)          \n");
    printf("=========================================================\n");
    printf("%-10s | %-8s | %-12s | %-15s\n", "Order ID", "Room No", "Status", "Est. Prep Time");
    printf("---------------------------------------------------------\n");

    int pending_count = 0;
    for (int i = 0; i < order_count; i++) {
        if (strcmp(orders[i].status, "Received") == 0 || strcmp(orders[i].status, "Preparing") == 0) {
            pending_count++;
            int max_prep = 0;

            // Kitchen tracking aggregates the maximum preparation item time limit
            for (int j = 0; j < orders[i].item_count; j++) {
                int m_idx = find_menu_item(orders[i].items[j].item_id);
                if (menu[m_idx].prep_time > max_prep) {
                    max_prep = menu[m_idx].prep_time;
                }
            }
            printf("%-10d | %-8d | %-12s | %d mins\n",
                   orders[i].order_id, orders[i].room_number, orders[i].status, max_prep);
        }
    }

    if (pending_count == 0) {
        printf("                     No pending orders!                  \n");
    }
    printf("=========================================================\n");
}

void update_status() {
    int id;
    printf("\nEnter Order ID to change status: ");
    scanf("%d", &id);

    int ord_idx = find_order(id);
    if (ord_idx == -1) {
        printf("Error: Order ID not found!\n");
        return;
    }

    printf("Current Status: %s\n", orders[ord_idx].status);
    printf("Choose New Status:\n1. Preparing\n2. Served\n3. Cancel\nSelect option (1-3): ");
    int choice;
    scanf("%d", &choice);

    if (choice == 1) strcpy(orders[ord_idx].status, "Preparing");
    else if (choice == 2) strcpy(orders[ord_idx].status, "Served");
    else if (choice == 3) {
        if (strcmp(orders[ord_idx].status, "Preparing") == 0) {
            printf("Error: Cannot cancel an order already in preparation!\n");
            return;
        }
        strcpy(orders[ord_idx].status, "Cancelled");
    } else {
        printf("Invalid Option.\n");
        return;
    }

    save_orders();
    printf("? Success: Order status updated to '%s'.\n", orders[ord_idx].status);
}

// --- Helper Functions ---
int generate_unique_id() {
    // Generates a simple random 4-digit unique numerical tracking tag
    int unique = 0;
    int candidate_id;
    while (!unique) {
        candidate_id = (rand() % 9000) + 1000;
        unique = 1;
        for (int i = 0; i < order_count; i++) {
            if (orders[i].order_id == candidate_id) {
                unique = 0;
                break;
            }
        }
    }
    return candidate_id;
}

int find_menu_item(int id) {
    for (int i = 0; i < menu_count; i++) {
        if (menu[i].item_id == id) return i;
    }
    return -1;
}

int find_order(int id) {
    for (int i = 0; i < order_count; i++) {
        if (orders[i].order_id == id) return i;
    }
    return -1;
}
