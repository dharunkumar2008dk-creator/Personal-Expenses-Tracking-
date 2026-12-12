#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_EXPENSES 1000
#define MAX_BUDGETS 120
#define FILE_NAME "expense_data.txt"

typedef struct {
    int id;
    char date[11];
    char category[30];
    double amount;
} Expense;

typedef struct {
    char month[8];
    double amount;
} Budget;

Expense expenses[MAX_EXPENSES];
Budget budgets[MAX_BUDGETS];

int expenseCount = 0;
int budgetCount = 0;

// Read a line safely
void readLine(const char *message, char *value, int size) {
    printf("%s", message);

    if (fgets(value, size, stdin) == NULL) {
        value[0] = '\0';
        return;
    }

    value[strcspn(value, "\n")] = '\0';
}

// Read integer
int readInt(const char *message) {
    char input[50];
    char *end;
    long value;

    while (1) {
        readLine(message, input, sizeof(input));
        value = strtol(input, &end, 10);

        while (isspace((unsigned char)*end))
            end++;

        if (end != input && *end == '\0')
            return (int)value;

        printf("Invalid input! Enter a number.\n");
    }
}

// Read positive amount
double readAmount(const char *message) {
    char input[50];
    char *end;
    double value;

    while (1) {
        readLine(message, input, sizeof(input));
        value = strtod(input, &end);

        while (isspace((unsigned char)*end))
            end++;

        if (end != input && *end == '\0' &&
            value > 0 && value < 1000000000.0) {
            return value;
        }

        printf("Enter a valid amount greater than zero.\n");
    }
}

// Validate date format DD/MM/YYYY
int validDate(const char *date) {
    int d, m, y;
    int days;

    if (strlen(date) != 10 ||
        date[2] != '/' || date[5] != '/')
        return 0;

    for (i = 0; i < 10; i++) {
        if (i == 2 || i == 5)
            continue;

        if (!isdigit((unsigned char)date[i]))
            return 0;
    }

    d = (date[0] - '0') * 10 + date[1] - '0';
    m = (date[3] - '0') * 10 + date[4] - '0';
    y = (date[6] - '0') * 1000 +
        (date[7] - '0') * 100 +
        (date[8] - '0') * 10 +
        date[9] - '0';

    if (y < 1900 || m < 1 || m > 12 || d < 1)
        return 0;

    int monthDays[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    days = monthDays[m - 1];

    if (m == 2 &&
        (y % 400 == 0 || (y % 4 == 0 && y % 100 != 0)))
        days = 29;

    return d <= days;
}

// Validate MM/YYYY
int validMonth(const char *month) {
    int m, y;

    if (strlen(month) != 7 || month[2] != '/')
        return 0;

    for (int i = 0; i < 7; i++) {
        if (i == 2)
            continue;

        if (!isdigit((unsigned char)month[i]))
            return 0;
    }

    m = (month[0] - '0') * 10 + month[1] - '0';
    y = (month[3] - '0') * 1000 +
        (month[4] - '0') * 100 +
        (month[5] - '0') * 10 +
        month[6] - '0';

    return m >= 1 && m <= 12 && y >= 1900;
}

// Extract MM/YYYY from DD/MM/YYYY
void getMonth(const char *date, char *month) {
    month[0] = date[3];
    month[1] = date[4];
    month[2] = '/';

    for (int i = 0; i < 4; i++)
        month[i + 3] = date[i + 6];

    month[7] = '\0';
}

// Find budget for a month
int findBudget(const char *month) {
    for (int i = 0; i < budgetCount; i++) {
        if (strcmp(budgets[i].month, month) == 0)
            return i;
    }

    return -1;
}

// Calculate monthly expense
double calculateMonthlyTotal(const char *month) {
    double total = 0;

    for (int i = 0; i < expenseCount; i++) {
        char expenseMonth[8];

        getMonth(expenses[i].date, expenseMonth);

        if (strcmp(expenseMonth, month) == 0)
            total += expenses[i].amount;
    }

    return total;
}

// Save all data
void saveData() {
    FILE *fp = fopen(FILE_NAME, "w");

    if (fp == NULL) {
        printf("Error saving data!\n");
        return;
    }

    for (int i = 0; i < expenseCount; i++) {
        fprintf(fp, "E|%d|%s|%s|%.2f\n",
                expenses[i].id,
                expenses[i].date,
                expenses[i].category,
                expenses[i].amount);
    }

    for (int i = 0; i < budgetCount; i++) {
        fprintf(fp, "B|%s|%.2f\n",
                budgets[i].month,
                budgets[i].amount);
    }

    fclose(fp);
}

// Load saved data
void loadData() {
    FILE *fp = fopen(FILE_NAME, "r");
    char line[200];

    if (fp == NULL)
        return;

    while (fgets(line, sizeof(line), fp)) {
        char type;

        if (sscanf(line, "%c", &type) != 1)
            continue;

        if (type == 'E' && expenseCount < MAX_EXPENSES) {
            Expense e;

            if (sscanf(line, "E|%d|%10[^|]|%29[^|]|%lf",
                       &e.id, e.date, e.category, &e.amount) == 4) {
                if (validDate(e.date) && e.amount > 0) {
                    expenses[expenseCount++] = e;
                }
            }
        }

        else if (type == 'B' && budgetCount < MAX_BUDGETS) {
            Budget b;

            if (sscanf(line, "B|%7[^|]|%lf",
                       b.month, &b.amount) == 2) {
                if (validMonth(b.month) && b.amount > 0) {
                    int index = findBudget(b.month);

                    if (index >= 0)
                        budgets[index].amount = b.amount;
                    else
                        budgets[budgetCount++] = b;
                }
            }
        }
    }

    fclose(fp);
}

// Add new expense
void addExpense() {
    if (expenseCount >= MAX_EXPENSES) {
        printf("Expense storage is full!\n");
        return;
    }

    Expense e;

    printf("\n========== ADD EXPENSE ==========\n");

    e.id = expenseCount + 1;

    while (1) {
        readLine("Enter date (DD/MM/YYYY): ",
                 e.date, sizeof(e.date));

        if (validDate(e.date))
            break;

        printf("Invalid date! Example: 10/12/2026\n");
    }

    printf("\nSelect Category:\n");
    printf("1. Food\n");
    printf("2. Travel\n");
    printf("3. Shopping\n");
    printf("4. Medical\n");
    printf("5. Entertainment\n");
    printf("6. Others\n");

    int choice = readInt("Enter category: ");

    switch (choice) {
        case 1: strcpy(e.category, "Food"); break;
        case 2: strcpy(e.category, "Travel"); break;
        case 3: strcpy(e.category, "Shopping"); break;
        case 4: strcpy(e.category, "Medical"); break;
        case 5: strcpy(e.category, "Entertainment"); break;
        case 6: strcpy(e.category, "Others"); break;

        default:
            printf("Invalid category!\n");
            return;
    }

    e.amount = readAmount("Enter expense amount: Rs.");

    expenses[expenseCount++] = e;

    saveData();

    printf("\nExpense added successfully!\n");
}

// View all expenses
void viewExpenses() {
    printf("\n========== ALL EXPENSES ==========\n");

    if (expenseCount == 0) {
        printf("No expenses found.\n");
        return;
    }

    printf("%-6s %-12s %-18s %12s\n",
           "ID", "Date", "Category", "Amount");

    printf("--------------------------------------------------\n");

    for (int i = 0; i < expenseCount; i++) {
        printf("%-6d %-12s %-18s Rs.%10.2f\n",
               expenses[i].id,
               expenses[i].date,
               expenses[i].category,
               expenses[i].amount);
    }
}

// Monthly category-wise report
void generateReport() {
    char month[8];

    printf("\n========== MONTHLY EXPENSE REPORT ==========\n");

    while (1) {
        readLine("Enter month (MM/YYYY): ",
                 month, sizeof(month));

        if (validMonth(month))
            break;

        printf("Invalid month! Example: 12/2026\n");
    }

    const char *categories[] = {
        "Food",
        "Travel",
        "Shopping",
        "Medical",
        "Entertainment",
        "Others"
    };

    double total = 0;

    printf("\nReport for %s\n", month);
    printf("---------------------------------------------\n");

    int found = 0;

    for (int c = 0; c < 6; c++) {
        double categoryTotal = 0;

        for (int i = 0; i < expenseCount; i++) {
            char expenseMonth[8];

            getMonth(expenses[i].date, expenseMonth);

            if (strcmp(expenseMonth, month) == 0 &&
                strcmp(expenses[i].category, categories[c]) == 0) {
                categoryTotal += expenses[i].amount;
            }
        }

        if (categoryTotal > 0) {
            printf("%-20s Rs.%.2f\n",
                   categories[c], categoryTotal);

            total += categoryTotal;
            found = 1;
        }
    }

    printf("---------------------------------------------\n");

    if (!found) {
        printf("No expenses recorded for this month.\n");
    }

    printf("TOTAL MONTHLY EXPENSE: Rs.%.2f\n", total);

    int index = findBudget(month);

    if (index >= 0) {
        double remaining = budgets[index].amount - total;

        printf("MONTHLY BUDGET: Rs.%.2f\n",
               budgets[index].amount);

        if (remaining >= 0) {
            printf("REMAINING BUDGET: Rs.%.2f\n",
                   remaining);
        } else {
            printf("BUDGET EXCEEDED BY: Rs.%.2f\n",
                   -remaining);
        }
    } else {
        printf("Monthly budget not set for this month.\n");
    }
}

// Set monthly budget
void setMonthlyBudget() {
    char month[8];

    printf("\n========== SET MONTHLY BUDGET ==========\n");

    while (1) {
        readLine("Enter month (MM/YYYY): ",
                 month, sizeof(month));

        if (validMonth(month))
            break;

        printf("Invalid month! Example: 12/2026\n");
    }

    double amount = readAmount("Enter monthly budget: Rs.");

    int index = findBudget(month);

    if (index >= 0) {
        budgets[index].amount = amount;
    } else {
        if (budgetCount >= MAX_BUDGETS) {
            printf("Budget storage is full!\n");
            return;
        }

        strcpy(budgets[budgetCount].month, month);
        budgets[budgetCount].amount = amount;
        budgetCount++;
    }

    saveData();

    printf("\nMonthly budget set successfully!\n");
    printf("Month: %s\n", month);
    printf("Budget: Rs.%.2f\n", amount);
}

// Check monthly budget
void checkBudget() {
    char month[8];

    printf("\n========== BUDGET STATUS ==========\n");

    while (1) {
        readLine("Enter month (MM/YYYY): ",
                 month, sizeof(month));

        if (validMonth(month))
            break;

        printf("Invalid month! Example: 12/2026\n");
    }

    int index = findBudget(month);

    if (index < 0) {
        printf("No budget set for %s.\n", month);
        return;
    }

    double total = calculateMonthlyTotal(month);
    double remaining = budgets[index].amount - total;

    printf("\nMonth: %s\n", month);
    printf("Monthly Budget: Rs.%.2f\n",
           budgets[index].amount);

    printf("Total Expenses: Rs.%.2f\n", total);

    if (remaining >= 0) {
        printf("Remaining Budget: Rs.%.2f\n", remaining);
    } else {
        printf("Budget Exceeded: Rs.%.2f\n", -remaining);
    }
}

// Main menu
int main() {
    int choice;

    loadData();

    printf("\n========================================\n");
    printf("   PERSONAL EXPENSE & BUDGET TRACKER\n");
    printf("========================================\n");

    while (1) {
        printf("\n============== MAIN MENU ==============\n");
        printf("1. Add Expense\n");
        printf("2. View All Expenses\n");
        printf("3. Monthly Expense Report\n");
        printf("4. Set Monthly Budget\n");
        printf("5. Check Budget Status\n");
        printf("6. Exit\n");
        printf("=======================================\n");

        choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1:
                addExpense();
                break;

            case 2:
                viewExpenses();
                break;

            case 3:
                generateReport();
                break;

            case 4:
                setMonthlyBudget();
                break;

            case 5:
                checkBudget();
                break;

            case 6:
                saveData();
                printf("\nData saved successfully!\n");
                printf("Thank you for using Expense Tracker!\n");
                return 0;

            default:
                printf("Invalid choice! Try again.\n");
        }
    }

    return 0;
}
